// Read-only, bounded Windows counters and module metadata. No input, payload reads or game calls.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.InteropServices;

public sealed class EU5ResourceCounters : IDisposable {
    [StructLayout(LayoutKind.Sequential)] struct Value { public uint Status; public double Number; }
    [StructLayout(LayoutKind.Sequential)] struct Item { public IntPtr Name; public Value Value; }
    [StructLayout(LayoutKind.Sequential)] struct Memory {
        public uint Length, Load;
        public ulong TotalPhysical, AvailablePhysical, TotalPageFile, AvailablePageFile,
            TotalVirtual, AvailableVirtual, AvailableExtendedVirtual;
    }
    [StructLayout(LayoutKind.Sequential)] struct Io {
        public ulong ReadOps, WriteOps, OtherOps, ReadBytes, WriteBytes, OtherBytes;
    }
    [DllImport("pdh.dll", CharSet=CharSet.Unicode)] static extern uint PdhOpenQueryW(string source, UIntPtr data, out IntPtr query);
    [DllImport("pdh.dll", CharSet=CharSet.Unicode)] static extern uint PdhAddEnglishCounterW(IntPtr query, string path, UIntPtr data, out IntPtr counter);
    [DllImport("pdh.dll")] static extern uint PdhCollectQueryData(IntPtr query);
    [DllImport("pdh.dll")] static extern uint PdhGetFormattedCounterValue(IntPtr counter, uint format, out uint type, out Value value);
    [DllImport("pdh.dll", CharSet=CharSet.Unicode)] static extern uint PdhGetFormattedCounterArrayW(IntPtr counter, uint format, ref uint bytes, out uint count, IntPtr buffer);
    [DllImport("pdh.dll")] static extern uint PdhCloseQuery(IntPtr query);
    [DllImport("kernel32.dll")] static extern bool GlobalMemoryStatusEx(ref Memory value);
    [DllImport("kernel32.dll")] static extern bool GetSystemTimes(out ulong idle, out ulong kernel, out ulong user);
    [DllImport("kernel32.dll")] static extern bool GetProcessIoCounters(IntPtr process, out Io io);
    [DllImport("kernel32.dll")] static extern IntPtr OpenThread(uint access, bool inherit, uint id);
    [DllImport("kernel32.dll")] static extern bool GetThreadTimes(IntPtr thread, out ulong created, out ulong exited, out ulong kernel, out ulong user);
    [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr handle);
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode)] static extern IntPtr GetModuleHandleW(string name);
    [DllImport("kernel32.dll", CharSet=CharSet.Ansi)] static extern IntPtr GetProcAddress(IntPtr module, string name);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window, out uint pid);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [UnmanagedFunctionPointer(CallingConvention.Winapi)] delegate int QueryStart(IntPtr thread, int kind, out IntPtr start, uint size, out uint returned);

    readonly Dictionary<string,IntPtr> handles = new Dictionary<string,IntPtr>();
    readonly Dictionary<int,ThreadState> previousThreads = new Dictionary<int,ThreadState>();
    readonly string installBin;
    readonly QueryStart queryStart;
    readonly int logical = Environment.ProcessorCount;
    IntPtr query;
    ulong previousIdle, previousKernel, previousUser;
    double previousAt, previousCpu = -1, previousCollectorCpu;
    long previousCreation;
    ulong previousRead, previousWrite;
    long coreBegin, coreEnd, proxyBegin, proxyEnd;
    double modulesAt = -100;
    int previousPid;
    readonly Stopwatch timer = Stopwatch.StartNew();
    public readonly Dictionary<string,uint> Availability = new Dictionary<string,uint>();
    sealed class ThreadState { public ulong Creation, Cpu; public string Role; public int ModuleProof; }

    public EU5ResourceCounters(string expectedBin) {
        if (IntPtr.Size != 8 || Marshal.SizeOf(typeof(Value)) != 16 || Marshal.SizeOf(typeof(Item)) != 24)
            throw new InvalidOperationException("COUNTER_ABI_MISMATCH");
        installBin = expectedBin;
        IntPtr address = GetProcAddress(GetModuleHandleW("ntdll.dll"), "NtQueryInformationThread");
        if (address != IntPtr.Zero) queryStart = Marshal.GetDelegateForFunctionPointer<QueryStart>(address);
        uint status = PdhOpenQueryW(null, UIntPtr.Zero, out query);
        if (status != 0) throw new InvalidOperationException("PDH_OPEN_" + status.ToString("X8"));
        Add("commit_bytes", @"\Memory\Committed Bytes");
        Add("commit_limit_bytes", @"\Memory\Commit Limit");
        Add("page_inputs_sec", @"\Memory\Pages Input/sec");
        Add("page_outputs_sec", @"\Memory\Pages Output/sec");
        Add("disk_read_bytes_sec", @"\PhysicalDisk(_Total)\Disk Read Bytes/sec");
        Add("disk_write_bytes_sec", @"\PhysicalDisk(_Total)\Disk Write Bytes/sec");
        Add("disk_queue", @"\PhysicalDisk(_Total)\Current Disk Queue Length");
        Add("disk_transfer_ms", @"\PhysicalDisk(_Total)\Avg. Disk sec/Transfer");
        Add("gpu_engines", @"\GPU Engine(*)\Utilization Percentage");
        Add("gpu_shared", @"\GPU Process Memory(*)\Shared Usage");
        Add("gpu_dedicated", @"\GPU Process Memory(*)\Dedicated Usage");
        PdhCollectQueryData(query);
        GetSystemTimes(out previousIdle, out previousKernel, out previousUser);
        previousAt = timer.Elapsed.TotalSeconds;
        previousCollectorCpu = Process.GetCurrentProcess().TotalProcessorTime.TotalSeconds;
    }
    void Add(string name, string path) {
        IntPtr handle; uint status = PdhAddEnglishCounterW(query,path,UIntPtr.Zero,out handle);
        Availability[name] = status;
        if (status == 0) handles[name] = handle;
    }
    object Scalar(string name, double scale = 1) {
        IntPtr handle; uint type; Value value;
        if (!handles.TryGetValue(name,out handle) || PdhGetFormattedCounterValue(handle,0x200,out type,out value)!=0 ||
            value.Status>1 || Double.IsNaN(value.Number) || Double.IsInfinity(value.Number)) return null;
        return value.Number * scale;
    }
    Dictionary<string,double> Array(string name) {
        var result = new Dictionary<string,double>(); IntPtr handle;
        if (!handles.TryGetValue(name,out handle)) return result;
        uint bytes=0,count=0;
        uint status=PdhGetFormattedCounterArrayW(handle,0x200|0x8000,ref bytes,out count,IntPtr.Zero);
        if(status!=0x800007D2 || bytes==0 || bytes>4*1024*1024 || count>8192) return result;
        IntPtr buffer=Marshal.AllocHGlobal((int)bytes);
        try {
            status=PdhGetFormattedCounterArrayW(handle,0x200|0x8000,ref bytes,out count,buffer);
            if(status!=0 || count>8192 || (ulong)count*24>bytes) return result;
            for(int i=0;i<(int)count;i++) {
                Item item=Marshal.PtrToStructure<Item>(IntPtr.Add(buffer,i*24));
                if(item.Value.Status>1 || item.Name==IntPtr.Zero || Double.IsNaN(item.Value.Number) || Double.IsInfinity(item.Value.Number)) continue;
                long p=item.Name.ToInt64(),b=buffer.ToInt64();
                if(p<b || p>=b+bytes) continue;
                int max=(int)Math.Min(512,(b+bytes-p)/2),length=0;
                while(length<max && Marshal.ReadInt16(item.Name,length*2)!=0) ++length;
                if(length==max) continue;
                string instance=Marshal.PtrToStringUni(item.Name,length);
                if(instance!=null && !result.ContainsKey(instance)) result[instance]=item.Value.Number;
            }
        } finally {Marshal.FreeHGlobal(buffer);}
        return result;
    }
    void Gpu(Dictionary<string,object> row,int pid) {
        var values=Array("gpu_engines");
        row["gpu_valid_engines"]=values.Count;
        var all=new Dictionary<string,double>(); var game=new Dictionary<string,double>();
        foreach(var value in values) {
            string s=value.Key; int separator=s.IndexOf("_luid_",StringComparison.Ordinal);
            if(separator<0 || !s.StartsWith("pid_",StringComparison.Ordinal)) continue;
            int owner; if(!Int32.TryParse(s.Substring(4,separator-4),out owner)) continue;
            string engine=s.Substring(separator+1);
            if(!all.ContainsKey(engine)) all[engine]=0;
            all[engine]+=Math.Max(0,value.Value);
            if(owner==pid) {if(!game.ContainsKey(engine))game[engine]=0;game[engine]+=Math.Max(0,value.Value);}
        }
        foreach(string kind in new[]{"3D","Copy","Compute","VideoDecode","VideoEncode"}) {
            double systemMax=0,gameMax=0;
            foreach(var v in all) if(v.Key.EndsWith("_engtype_"+kind,StringComparison.Ordinal))systemMax=Math.Max(systemMax,v.Value);
            foreach(var v in game) if(v.Key.EndsWith("_engtype_"+kind,StringComparison.Ordinal))gameMax=Math.Max(gameMax,v.Value);
            row["gpu_system_"+kind+"_busiest_engine_pct"]=values.Count==0?(object)null:Math.Min(100,systemMax);
            row["gpu_eu5_"+kind+"_busiest_engine_pct"]=values.Count==0?(object)null:Math.Min(100,gameMax);
        }
        foreach(string name in new[]{"gpu_shared","gpu_dedicated"}) {
            var memory=Array(name); double bytes=0; bool seen=false;
            foreach(var value in memory) if(value.Key.StartsWith("pid_"+pid+"_",StringComparison.Ordinal)) {bytes+=value.Value;seen=true;}
            row[name+"_eu5_bytes"]=seen?(object)bytes:null;
        }
    }
    void Modules(Process process,double now) {
        if(now-modulesAt<10) return;
        modulesAt=now;
        try {
            foreach(ProcessModule m in process.Modules) {
                if(!String.Equals(System.IO.Path.GetDirectoryName(m.FileName),installBin,StringComparison.OrdinalIgnoreCase)) continue;
                if(String.Equals(m.ModuleName,"EU5AccessCore.dll",StringComparison.OrdinalIgnoreCase)) {coreBegin=m.BaseAddress.ToInt64();coreEnd=coreBegin+m.ModuleMemorySize;}
                if(String.Equals(m.ModuleName,"VERSION.dll",StringComparison.OrdinalIgnoreCase)) {proxyBegin=m.BaseAddress.ToInt64();proxyEnd=proxyBegin+m.ModuleMemorySize;}
            }
        } catch { }
    }
    string Role(IntPtr handle) {
        if(queryStart==null) return "unknown";
        IntPtr start;uint returned;
        try {
            if(queryStart(handle,9,out start,(uint)IntPtr.Size,out returned)!=0 || returned!=(uint)IntPtr.Size) return "unknown";
        } catch {return "unknown";}
        long address=start.ToInt64();
        if(coreBegin!=0 && address>=coreBegin && address<coreEnd)return "core_start";
        if(proxyBegin!=0 && address>=proxyBegin && address<proxyEnd)return "proxy_worker";
        return "other";
    }
    void Threads(Process process,Dictionary<string,object> row,double dt) {
        double proxy=0,core=0,window=0,total=0; int valid=0,proxyCount=0,coreCount=0,unknownCount=0;
        bool proxyValid=false,coreValid=false,windowValid=false;
        int moduleProof=(coreBegin!=0?1:0)+(proxyBegin!=0?2:0);
        uint owner=0,main=0;
        try {main=GetWindowThreadProcessId(process.MainWindowHandle,out owner);if(owner!=(uint)process.Id)main=0;} catch { }
        var alive=new HashSet<int>();
        try {
            var threads=process.Threads;
            if(threads.Count>512) {row["threads_refused_bound"]=1;return;}
            foreach(ProcessThread thread in threads) {
                int id=thread.Id;alive.Add(id); IntPtr h=OpenThread(0x40,false,(uint)id);
                if(h==IntPtr.Zero)continue;
                try {
                    ulong creation,exit,kernel,user;
                    if(!GetThreadTimes(h,out creation,out exit,out kernel,out user))continue;
                    ulong cpu=kernel+user; ThreadState old;
                    string role=previousThreads.TryGetValue(id,out old) && old.Creation==creation ? old.Role : Role(h);
                    // Reclassify once our modules become visible; no game memory is read.
                    if(old==null || old.Creation!=creation || old.ModuleProof!=moduleProof)role=Role(h);
                    if(role=="proxy_worker")proxyCount++;
                    if(role=="core_start")coreCount++;
                    if(role=="unknown")unknownCount++;
                    if(old!=null && old.Creation==creation && cpu>=old.Cpu) {
                        double pct=(cpu-old.Cpu)/10000000.0/dt*100; total+=pct;valid++;
                        if(role=="proxy_worker"){proxy+=pct;proxyValid=true;}
                        if(role=="core_start"){core+=pct;coreValid=true;}
                        if(id==(int)main){window+=pct;windowValid=true;}
                    }
                    previousThreads[id]=new ThreadState{Creation=creation,Cpu=cpu,Role=role,ModuleProof=moduleProof};
                } finally {CloseHandle(h);}
            }
            row["thread_count"]=threads.Count;
        } catch {row["threads_refused_bound"]=1;}
        var obsolete=new List<int>();foreach(var pair in previousThreads)if(!alive.Contains(pair.Key))obsolete.Add(pair.Key);
        foreach(int id in obsolete)previousThreads.Remove(id);
        row["thread_valid_deltas"]=valid;row["proxy_worker_count"]=proxyCount;row["core_start_count"]=coreCount;row["unknown_thread_roles"]=unknownCount;
        row["proxy_worker_cpu_one_core_pct"]=proxyValid?(object)proxy:null;
        row["core_start_cpu_one_core_pct"]=coreValid?(object)core:null;
        row["window_thread_cpu_one_core_pct"]=windowValid?(object)window:null;
        row["tracked_threads_cpu_one_core_pct"]=valid==0?(object)null:total;
        row["window_thread_id"]=main;
    }
    public Dictionary<string,object> Sample(int pid) {
        double now=timer.Elapsed.TotalSeconds,dt=now-previousAt;
        var row=new Dictionary<string,object>(); row["elapsed_sec"]=now;row["interval_sec"]=dt;row["logical_processors"]=logical;
        var sample=Stopwatch.StartNew();uint status=PdhCollectQueryData(query);row["pdh_collect_status"]=status;
        ulong idle,kernel,user;
        if(GetSystemTimes(out idle,out kernel,out user)) {
            ulong busyDelta=(kernel-previousKernel)+(user-previousUser),idleDelta=idle-previousIdle;
            row["system_cpu_pct"]=busyDelta==0?(object)null:100.0*(busyDelta-idleDelta)/busyDelta;
            previousIdle=idle;previousKernel=kernel;previousUser=user;
        }
        Memory memory=new Memory{Length=(uint)Marshal.SizeOf(typeof(Memory))};
        if(GlobalMemoryStatusEx(ref memory)) {row["ram_total_bytes"]=memory.TotalPhysical;row["ram_available_bytes"]=memory.AvailablePhysical;row["ram_load_pct"]=memory.Load;}
        foreach(string name in new[]{"commit_bytes","commit_limit_bytes","page_inputs_sec","page_outputs_sec","disk_read_bytes_sec","disk_write_bytes_sec","disk_queue"})row[name]=status==0?Scalar(name):null;
        row["disk_transfer_ms"]=status==0?Scalar("disk_transfer_ms",1000):null;
        Gpu(row,pid);
        row["target_pid"]=pid;
        uint foregroundOwner;
        GetWindowThreadProcessId(GetForegroundWindow(),out foregroundOwner);
        row["eu5_foreground"]=pid>0 && foregroundOwner==(uint)pid ? 1 : 0;
        if(pid>0) {
            using(Process process=Process.GetProcessById(pid)) {
                long creation=process.StartTime.ToFileTimeUtc();double cpu=process.TotalProcessorTime.TotalSeconds;
                row["target_creation"]=creation;row["eu5_working_set_bytes"]=process.WorkingSet64;row["eu5_private_bytes"]=process.PrivateMemorySize64;
                if(previousPid==pid && previousCreation==creation && previousCpu>=0 && cpu>=previousCpu) {
                    row["eu5_cpu_one_core_pct"]=(cpu-previousCpu)/dt*100;
                    row["eu5_cpu_system_pct"]=(cpu-previousCpu)/dt*100/logical;
                } else {previousThreads.Clear();coreBegin=coreEnd=proxyBegin=proxyEnd=0;modulesAt=-100;}
                Io io;if(GetProcessIoCounters(process.Handle,out io)) {
                    if(previousPid==pid && previousCreation==creation && io.ReadBytes>=previousRead && io.WriteBytes>=previousWrite) {
                        row["eu5_io_read_bytes_sec"]=(io.ReadBytes-previousRead)/dt;row["eu5_io_write_bytes_sec"]=(io.WriteBytes-previousWrite)/dt;
                    }
                    previousRead=io.ReadBytes;previousWrite=io.WriteBytes;
                }
                Modules(process,now);Threads(process,row,dt);
                row["core_module_seen"]=coreBegin!=0?1:0;row["proxy_module_seen"]=proxyBegin!=0?1:0;
                previousPid=pid;previousCreation=creation;previousCpu=cpu;
            }
        }
        using(Process me=Process.GetCurrentProcess()) {
            double cpu=me.TotalProcessorTime.TotalSeconds;row["collector_cpu_system_pct"]=(cpu-previousCollectorCpu)/dt*100/logical;previousCollectorCpu=cpu;
        }
        row["collector_sample_ms"]=sample.Elapsed.TotalMilliseconds;
        previousAt=now;return row;
    }
    public void Dispose(){if(query!=IntPtr.Zero){PdhCloseQuery(query);query=IntPtr.Zero;}}
}

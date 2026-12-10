/* Exact-build bounded analysis. Imports only into transient Ghidra memory.
 * No autoanalysis, program save, process access, game calls or game copy.
 * Decompiled bodies/instructions are confined to the approved TEMP report. */
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import ghidra.GhidraApplicationLayout;
import ghidra.framework.Application;
import ghidra.framework.HeadlessGhidraApplicationConfiguration;
import ghidra.app.util.importer.ProgramLoader;
import ghidra.app.util.opinion.Loader;
import ghidra.app.util.opinion.LoadResults;
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;
import ghidra.util.task.TaskMonitor;

public class Eu5CompatDecompiler {
    static final String DB67_HASH="DB67ACCAC67AD607ADD20861E416C174F07192645831182F6DD96B2F46FBCB33";
    static final String EXE_5D52_HASH="5D52D6329A34D3978533BE7492882A807A92AA964E25D94E991B3233865C4BDE";
    public static void main(String[] args) throws Exception {
        if(args.length!=4 && args.length!=5) throw new IllegalArgumentException("install exe targets report [profile]");
        String hash=switch(args.length==4?"DB67":args[4]) {
            case "DB67" -> DB67_HASH;
            case "5D52" -> EXE_5D52_HASH;
            default -> throw new IllegalArgumentException("UNKNOWN_PROFILE");
        };
        Path reportPath=Path.of(args[3]).toAbsolutePath().normalize();
        Path scratch=Path.of(java.util.Objects.requireNonNull(System.getProperty("eu5access.ghidra.scratch"), "TEMP_SCRATCH_REQUIRED")).toAbsolutePath().normalize();
        if(!reportPath.startsWith(scratch) || Files.exists(reportPath)) throw new IllegalArgumentException("TEMP_NEW_REPORT_REQUIRED");
        List<String> targets=Files.readAllLines(Path.of(args[2]),StandardCharsets.UTF_8);
        if(targets.isEmpty() || targets.size()>32) throw new IllegalArgumentException("TARGET_COUNT");
        long total=0;
        for(String target:targets) {
            if(!target.matches("[0-9A-Fa-f]{1,8}:[0-9A-Fa-f]{1,5}:[A-Za-z][A-Za-z0-9_]{0,79}")) throw new IllegalArgumentException("TARGET_FORMAT");
            long length=Long.parseLong(target.split(":")[1],16);
            if(length<1 || length>0x10000)throw new IllegalArgumentException("TARGET_LENGTH");
            total+=length;
        }
        if(total>0x30000)throw new IllegalArgumentException("TOTAL_LENGTH");
        HeadlessGhidraApplicationConfiguration config=new HeadlessGhidraApplicationConfiguration();
        config.setApplicationLogFile(new File(args[3]+".log"));
        Application.initializeApplication(new GhidraApplicationLayout(new File(args[0])),config);
        Object consumer=new Object();
        System.out.println("IMPORT_TRANSIENT_NO_AUTOANALYSIS");
        try(LoadResults<Program> loaded=ProgramLoader.builder().source(new File(args[1])).addLoaderArg(Loader.COMMAND_LINE_ARG_PREFIX+"-ordinalLookup","false").addLoaderArg(Loader.COMMAND_LINE_ARG_PREFIX+"-loadLibraries","false").load()) {
            Program program=loaded.getPrimaryDomainObject(consumer);
            DecompInterface decompiler=new DecompInterface();
            int transaction=-1;
            try(PrintWriter report=new PrintWriter(Files.newBufferedWriter(reportPath,StandardCharsets.UTF_8,StandardOpenOption.CREATE_NEW))) {
                if(!hash.equalsIgnoreCase(program.getExecutableSHA256()))throw new IllegalStateException("EXE_HASH_MISMATCH");
                report.println("EXE_SHA256="+program.getExecutableSHA256());
                report.println("GHIDRA="+Application.getApplicationVersion()+" LANGUAGE="+program.getLanguageID()+" COMPILER="+program.getCompilerSpec().getCompilerSpecID());
                transaction=program.startTransaction("bounded transient compatibility analysis");
                for(String target:targets) {
                    String[] fields=target.split(":");
                    Address start=program.getImageBase().add(Long.parseLong(fields[0],16));
                    AddressSet body=new AddressSet(start,start.add(Long.parseLong(fields[1],16)-1));
                    program.getListing().clearCodeUnits(start,body.getMaxAddress(),false);
                    DisassembleCommand command=new DisassembleCommand(start,body,true);
                    command.enableCodeAnalysis(false);
                    if(!command.applyTo(program,TaskMonitor.DUMMY))report.println("DISASSEMBLY_STATUS="+command.getStatusMsg());
                    Function f=program.getFunctionManager().getFunctionAt(start);
                    if(f==null) {
                        List<Address> overlaps=new ArrayList<>();
                        program.getFunctionManager().getFunctionsOverlapping(body).forEachRemaining(x->overlaps.add(x.getEntryPoint()));
                        for(Address overlap:overlaps)program.getFunctionManager().removeFunction(overlap);
                        f=program.getFunctionManager().createFunction(fields[2],start,body,SourceType.USER_DEFINED);
                    }
                    f.setBody(body);
                    f.setName(fields[2],SourceType.USER_DEFINED);
                }
                decompiler.toggleCCode(true);
                decompiler.setSimplificationStyle("decompile");
                if(!decompiler.openProgram(program))throw new IllegalStateException(decompiler.getLastMessage());
                for(String target:targets) {
                    String[] fields=target.split(":");
                    Address start=program.getImageBase().add(Long.parseLong(fields[0],16));
                    Function function=program.getFunctionManager().getFunctionAt(start);
                    report.println("\nFUNCTION "+target);
                    DecompileResults result=decompiler.decompileFunction(function,45,TaskMonitor.DUMMY);
                    if(result.decompileCompleted())report.println(result.getDecompiledFunction().getC());
                    else report.println("DECOMPILE_FAILED="+result.getErrorMessage());
                    report.println("INSTRUCTIONS");
                    program.getListing().getInstructions(function.getBody(),true).forEachRemaining(x->report.println(x.getAddress()+" "+x));
                    report.flush();
                    System.out.println("TARGET_COMPLETE "+fields[2]+" decompile="+result.decompileCompleted());
                }
            } finally {
                decompiler.dispose();
                if(transaction!=-1)program.endTransaction(transaction,false);
                program.release(consumer);
            }
        }
    }
}

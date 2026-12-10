/* Dedicated exact-body static research; no game execution or saved edits. */
import java.io.File;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardOpenOption;
import java.util.ArrayList;
import java.util.Iterator;
import ghidra.GhidraApplicationLayout;
import ghidra.framework.Application;
import ghidra.framework.HeadlessGhidraApplicationConfiguration;
import ghidra.base.project.GhidraProject;
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.SourceType;
import ghidra.util.task.TaskMonitor;

public final class Eu5PresetPickGeometryDecompiler {
    private static boolean exactBody(Function function, Address start, Address end, long length) {
        AddressSetView actual = function.getBody();
        return actual.getNumAddresses() == length && start.equals(actual.getMinAddress()) &&
               end.equals(actual.getMaxAddress());
    }

    public static void main(String[] args) throws Exception {
        if (args.length < 6 || args.length > 12)
            throw new IllegalArgumentException("install projectdir project report 2..8 rva:length:label");
        Path scratch = Path.of(System.getenv("TEMP"), "eu5-ghidra-static").toRealPath();
        Path projectPath = Path.of(args[1]).toRealPath();
        Path reportPath = Path.of(args[3]).toAbsolutePath().normalize();
        Path reportDirectory = reportPath.getParent().toRealPath();
        if (!scratch.equals(projectPath) || !args[2].equals("EU5Static") ||
            !scratch.equals(reportDirectory.getParent()) ||
            !reportDirectory.getFileName().toString().startsWith("preset-pick-geometry-20261020-") ||
            !reportDirectory.getFileName().toString().endsWith(".run") ||
            !reportPath.getFileName().toString().matches("preset-pick-geometry-20261020-[A-Za-z0-9-]+\\.txt") ||
            Files.exists(reportPath) || Files.exists(Path.of(args[3]+".log")))
            throw new IllegalArgumentException("EXISTING_TEMP_PROJECT_AND_NEW_TEMP_OUTPUT_REQUIRED");

        int count = args.length-4;
        long[] rvas = new long[count], lengths = new long[count];
        String[] names = new String[count];
        boolean firstHelper = false, secondHelper = false;
        for (int i=0; i<count; ++i) {
            String[] fields = args[i+4].split(":", -1);
            if (fields.length != 3 || !fields[0].matches("[0-9A-F]{1,8}") ||
                !fields[1].matches("[0-9A-F]{1,4}") || !fields[2].matches("[A-Za-z][A-Za-z0-9]{0,47}"))
                throw new IllegalArgumentException("TARGET_FORMAT");
            rvas[i] = Long.parseLong(fields[0],16);
            lengths[i] = Long.parseLong(fields[1],16);
            names[i] = fields[2];
            if (rvas[i] <= 0 || lengths[i] <= 0 || lengths[i] > 4096 || rvas[i]+lengths[i] > 0x89A0000L ||
                rvas[i] == 0x30EA0C0L) throw new IllegalArgumentException("TARGET_LIMIT");
            firstHelper |= rvas[i] == 0x30DBAF0L;
            secondHelper |= rvas[i] == 0x30DBC50L;
            for (int j=0; j<i; ++j)
                if (rvas[i] < rvas[j]+lengths[j] && rvas[j] < rvas[i]+lengths[i])
                    throw new IllegalArgumentException("OVERLAPPING_TARGETS");
        }
        if (!firstHelper || !secondHelper) throw new IllegalArgumentException("EXACT_HELPERS_REQUIRED");

        System.setProperty("java.awt.headless", "true");
        HeadlessGhidraApplicationConfiguration config = new HeadlessGhidraApplicationConfiguration();
        config.setApplicationLogFile(new File(args[3]+".log"));
        Application.initializeApplication(new GhidraApplicationLayout(new File(args[0])), config);
        GhidraProject project = GhidraProject.openProject(args[1], args[2], true);
        Program program = null;
        DecompInterface decompiler = new DecompInterface();
        int transaction = -1;
        try (PrintWriter report = new PrintWriter(Files.newBufferedWriter(reportPath,
                StandardCharsets.UTF_8, StandardOpenOption.CREATE_NEW, StandardOpenOption.WRITE))) {
            program = project.openProgram("/", "eu5.exe", false);
            String expected = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF";
            if (!expected.equalsIgnoreCase(program.getExecutableSHA256()))
                throw new IllegalStateException("UNSUPPORTED_PROJECT_HASH");
            report.println("GHIDRA_VERSION="+Application.getApplicationVersion());
            report.println("EXE_SHA256="+program.getExecutableSHA256());
            report.println("LANGUAGE="+program.getLanguageID()+" COMPILER="+program.getCompilerSpec().getCompilerSpecID());
            report.println("EXACT_BODY=1 TARGET_LIMIT=8 BYTE_LIMIT_PER_TARGET=4096 AUTO_ANALYSIS=0 SAVE=0");
            transaction = program.startTransaction("preset exact-body scratch (always rolled back)");
            for (int i=0; i<count; ++i) {
                Address start = program.getImageBase().add(rvas[i]);
                Address end = start.add(lengths[i]-1);
                MemoryBlock block = program.getMemory().getBlock(start);
                if (block == null || !block.isExecute() || !block.contains(end))
                    throw new IllegalStateException("TARGET_OUTSIDE_EXECUTABLE_BLOCK");
                AddressSet body = new AddressSet(start,end);
                Iterator<Function> overlaps = program.getFunctionManager().getFunctionsOverlapping(body);
                ArrayList<Address> oldEntries = new ArrayList<>();
                while (overlaps.hasNext()) oldEntries.add(overlaps.next().getEntryPoint());
                // Even an already named function is replaced inside this rollback
                // transaction. Its historic larger body must not widen this run.
                for (Address oldEntry : oldEntries) {
                    report.println("SCRATCH_REMOVE_OVERLAP="+oldEntry+" TARGET="+names[i]);
                    if (!program.getFunctionManager().removeFunction(oldEntry))
                        throw new IllegalStateException("SCRATCH_REMOVE_FAILED");
                }
                DisassembleCommand disassemble = new DisassembleCommand(start,body,true);
                disassemble.enableCodeAnalysis(false);
                if (!disassemble.applyTo(program,TaskMonitor.DUMMY))
                    throw new IllegalStateException("BOUNDED_DISASSEMBLY_FAILED "+disassemble.getStatusMsg());
                Function function = program.getFunctionManager().createFunction(names[i],start,body,SourceType.USER_DEFINED);
                if (function == null) throw new IllegalStateException("EXACT_FUNCTION_CREATE_FAILED");
                function.setBody(body);
                function.setInline(false);
                if (!exactBody(function,start,end,lengths[i])) throw new IllegalStateException("EXACT_BODY_MISMATCH");
            }
            decompiler.toggleCCode(true);
            decompiler.setSimplificationStyle("decompile");
            if (!decompiler.openProgram(program)) throw new IllegalStateException(decompiler.getLastMessage());
            boolean completed = true;
            for (int i=0; i<count; ++i) {
                Address start = program.getImageBase().add(rvas[i]);
                Address end = start.add(lengths[i]-1);
                Function function = program.getFunctionManager().getFunctionAt(start);
                if (function == null || !exactBody(function,start,end,lengths[i]))
                    throw new IllegalStateException("BODY_CHANGED_BEFORE_DECOMPILE");
                report.println("\nFUNCTION RVA="+Long.toHexString(rvas[i]).toUpperCase()+
                    " LENGTH="+Long.toHexString(lengths[i]).toUpperCase()+" NAME="+names[i]+" EXACT_BODY=1");
                DecompileResults result = decompiler.decompileFunction(function,30,TaskMonitor.DUMMY);
                if (!exactBody(function,start,end,lengths[i])) throw new IllegalStateException("BODY_CHANGED_AFTER_DECOMPILE");
                if (!result.decompileCompleted()) {
                    report.println("DECOMPILE_FAILED="+result.getErrorMessage());
                    completed = false;
                } else report.println(result.getDecompiledFunction().getC());
                report.flush();
                if (report.checkError()) throw new IllegalStateException("REPORT_WRITE_FAILED");
                System.out.println("GHIDRA_DECOMPILED "+names[i]+" exact_body=true complete="+result.decompileCompleted());
            }
            if (!completed) throw new IllegalStateException("INCOMPLETE_TARGET_DECOMPILATION");
        } finally {
            decompiler.dispose();
            if (program != null && transaction != -1) program.endTransaction(transaction,false);
            project.close();
        }
    }
}

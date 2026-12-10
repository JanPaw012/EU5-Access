/* Local, bounded Ghidra decompilation; no game execution or saved project edits. */
import java.io.File;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import ghidra.GhidraApplicationLayout;
import ghidra.framework.Application;
import ghidra.framework.HeadlessGhidraApplicationConfiguration;
import ghidra.base.project.GhidraProject;
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;
import ghidra.util.task.TaskMonitor;

public class Eu5TargetDecompiler {
    public static void main(String[] args) throws Exception {
        if (args.length < 5) throw new IllegalArgumentException("install projectdir project report rva:length:label...");
        System.setProperty("java.awt.headless", "true");
        HeadlessGhidraApplicationConfiguration config = new HeadlessGhidraApplicationConfiguration();
        config.setApplicationLogFile(new File(args[3] + ".log"));
        Application.initializeApplication(new GhidraApplicationLayout(new File(args[0])), config);
        GhidraProject project = GhidraProject.openProject(args[1], args[2], true);
        Program program = null;
        DecompInterface decompiler = new DecompInterface();
        int transaction = -1;
        try (PrintWriter report = new PrintWriter(args[3], StandardCharsets.UTF_8)) {
            program = project.openProgram("/", "eu5.exe", false);
            String expected = "C0DB888DA5E132CD6AB50C2C531C7CAE419488BEA0054CF8AC348616332683EF";
            if (!expected.equalsIgnoreCase(program.getExecutableSHA256()))
                throw new IllegalStateException("UNSUPPORTED_PROJECT_HASH " + program.getExecutableSHA256());
            report.println("GHIDRA_VERSION=" + Application.getApplicationVersion());
            report.println("EXE_SHA256=" + program.getExecutableSHA256());
            report.println("LANGUAGE=" + program.getLanguageID() + " COMPILER=" + program.getCompilerSpec().getCompilerSpecID());
            transaction = program.startTransaction("bounded scratch decompilation (rolled back)");
            for (int i=4; i<args.length; i++) {
                String[] fields = args[i].split(":", 3);
                long rva = Long.parseLong(fields[0],16), length = Long.parseLong(fields[1],16);
                if (length <= 0 || length > 0x10000) throw new IllegalArgumentException("BOUNDS");
                Address start = program.getImageBase().add(rva);
                AddressSet body = new AddressSet(start, start.add(length-1));
                DisassembleCommand disassemble = new DisassembleCommand(start, body, true);
                disassemble.enableCodeAnalysis(false);
                if (!disassemble.applyTo(program, TaskMonitor.DUMMY))
                    report.println("DISASSEMBLY_STATUS=" + disassemble.getStatusMsg());
                Function function = program.getFunctionManager().getFunctionAt(start);
                if (function == null) {
                    java.util.Iterator<Function> overlaps = program.getFunctionManager().getFunctionsOverlapping(body);
                    java.util.ArrayList<Address> oldEntries = new java.util.ArrayList<>();
                    while (overlaps.hasNext()) oldEntries.add(overlaps.next().getEntryPoint());
                    for (Address oldEntry : oldEntries) {
                        report.println("SCRATCH_REMOVE_OVERLAP=" + oldEntry + " TARGET=" + fields[2]);
                        program.getFunctionManager().removeFunction(oldEntry);
                    }
                    function = program.getFunctionManager().createFunction(fields[2], start, body, SourceType.USER_DEFINED);
                }
                function.setName(fields[2], SourceType.USER_DEFINED);
            }
            decompiler.toggleCCode(true);
            decompiler.setSimplificationStyle("decompile");
            if (!decompiler.openProgram(program)) throw new IllegalStateException(decompiler.getLastMessage());
            for (int i=4; i<args.length; i++) {
                String[] fields = args[i].split(":",3);
                Address start = program.getImageBase().add(Long.parseLong(fields[0],16));
                Function function = program.getFunctionManager().getFunctionAt(start);
                report.println("\nFUNCTION RVA=" + fields[0] + " NAME=" + fields[2]);
                DecompileResults result = decompiler.decompileFunction(function, 30, TaskMonitor.DUMMY);
                if (!result.decompileCompleted()) report.println("DECOMPILE_FAILED=" + result.getErrorMessage());
                else report.println(result.getDecompiledFunction().getC());
                report.flush();
                System.out.println("GHIDRA_DECOMPILED " + fields[2] + " complete=" + result.decompileCompleted());
            }
        } finally {
            decompiler.dispose();
            if (program != null && transaction != -1) program.endTransaction(transaction, false);
            project.close();
        }
    }
}

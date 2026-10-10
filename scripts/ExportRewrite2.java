// Round 2: decompile functions CONTAINING given addresses (dedupe), createFunction if missing.
// Usage: -postScript ExportRewrite2.java <outdir> <addrfile> -scriptPath <dir>
// addrfile: one hex address per line (with or without 0x).
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import ghidra.program.model.symbol.*;
import ghidra.util.task.TaskMonitor;
import java.io.*;
import java.util.*;

public class ExportRewrite2 extends GhidraScript {
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) {
            printerr("need outdir + addrfile");
            return;
        }
        File out = new File(args[0]);
        out.mkdirs();
        List<String> addrs = new ArrayList<>();
        BufferedReader br = new BufferedReader(new FileReader(args[1]));
        String line;
        while ((line = br.readLine()) != null) {
            line = line.trim().toLowerCase().replace("0x", "");
            if (!line.isEmpty()) addrs.add(line);
        }
        br.close();

        Program p = currentProgram;
        FunctionManager fm = p.getFunctionManager();
        LinkedHashMap<Address, String> targets = new LinkedHashMap<>();
        for (String t : addrs) {
            Address a = p.getAddressFactory().getDefaultAddressSpace().getAddress("0x" + t);
            Function f = fm.getFunctionContaining(a);
            if (f == null) {
                // define a Thumb function at this address, then re-query containing
                try {
                    CreateFunctionCmdHelper.create(p, a, true, monitor);
                } catch (Exception e) {
                    println("createFunction failed at " + t + ": " + e);
                }
                f = fm.getFunctionContaining(a);
            }
            if (f != null) targets.put(f.getEntryPoint(), f.getName());
            else println("no function for " + t);
        }
        println("decompile targets: " + targets.size());

        File dd = new File(out, "decomp2");
        dd.mkdirs();
        DecompInterface di = new DecompInterface();
        di.openProgram(p);
        for (Map.Entry<Address, String> e : targets.entrySet()) {
            Function f = fm.getFunctionAt(e.getKey());
            String tag = e.getValue() + "_" + e.getKey().toString().replace(":", "");
            try {
                DecompileResults r = di.decompileFunction(f, 90, TaskMonitor.DUMMY);
                PrintWriter pw = new PrintWriter(new File(dd, tag + ".c"));
                if (r != null && r.getDecompiledFunction() != null)
                    pw.println(r.getDecompiledFunction().getC());
                else
                    pw.println("// decompile FAILED for " + tag);
                pw.close();
            } catch (Exception ex) {
                PrintWriter pw = new PrintWriter(new File(dd, "FAIL_" + tag + ".txt"));
                pw.println(ex.toString());
                pw.close();
            }
        }
        di.dispose();

        // callers of key shims
        String[] watch = {"0800d5bc", "08015224", "08000698", "08004040", "0800060c"};
        PrintWriter xr = new PrintWriter(new File(out, "xrefs_shims.txt"));
        for (String t : watch) {
            Address a = p.getAddressFactory().getDefaultAddressSpace().getAddress("0x" + t);
            Function f = fm.getFunctionAt(a);
            xr.println("== callers of " + t + " ==");
            if (f != null) {
                Set<Function> callers = f.getCallingFunctions(monitor);
                for (Function c : callers) xr.println("  " + c.getEntryPoint() + " " + c.getName());
                xr.println("  count=" + callers.size());
            } else xr.println("  (no function defined)");
        }
        xr.close();
        println("ExportRewrite2 done -> " + out.getAbsolutePath());
    }

    // local helper to avoid depending on other classes
    static class CreateFunctionCmdHelper {
        static void create(Program p, Address a, boolean thumb, TaskMonitor m) throws Exception {
            ghidra.app.cmd.function.CreateFunctionCmd cmd =
                new ghidra.app.cmd.function.CreateFunctionCmd(null, a, null, ghidra.program.model.symbol.SourceType.ANALYSIS);
            cmd.applyTo(p, m);
        }
    }
}

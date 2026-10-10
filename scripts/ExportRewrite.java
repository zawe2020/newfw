// Rewrite baseline export: full disassembly + targeted decompiles + xref dumps.
// Usage (headless): -postScript ExportRewrite.java <outdir> -scriptPath <dir>
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;
import ghidra.program.model.address.*;
import ghidra.program.model.symbol.*;
import ghidra.util.task.TaskMonitor;
import java.io.*;
import java.util.*;

public class ExportRewrite extends GhidraScript {
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 1) {
            printerr("need outdir arg");
            return;
        }
        File out = new File(args[0]);
        out.mkdirs();
        Program p = currentProgram;
        Listing listing = p.getListing();

        // 1. Full disassembly: addr bytesHex mnemonic operands
        PrintWriter dis = new PrintWriter(new File(out, "disasm.txt"));
        InstructionIterator ins = listing.getInstructions(true);
        long nins = 0;
        while (ins.hasNext()) {
            Instruction i = ins.next();
            byte[] b = new byte[i.getLength()];
            try {
                p.getMemory().getBytes(i.getMinAddress(), b);
            } catch (Exception e) {
                Arrays.fill(b, (byte) 0);
            }
            StringBuilder sb = new StringBuilder();
            for (byte x : b) sb.append(String.format("%02x", x));
            dis.println(i.getMinAddress() + " " + sb + " " + i.getMnemonicString()
                + " " + i.getDefaultOperandRepresentation(0)
                + (i.getNumOperands() > 1 ? "," + i.getDefaultOperandRepresentation(1) : "")
                + (i.getNumOperands() > 2 ? "," + i.getDefaultOperandRepresentation(2) : ""));
            nins++;
        }
        dis.close();
        println("disasm instructions: " + nins);

        // 2. Data blocks (non-code defined data with values)
        PrintWriter dat = new PrintWriter(new File(out, "data.txt"));
        DataIterator datas = listing.getDefinedData(true);
        while (datas.hasNext()) {
            Data d = datas.next();
            Object v = d.getValue();
            if (v instanceof String) {
                String s = ((String) v).replace("\n", "\\n");
                if (s.length() >= 3) dat.println(d.getMinAddress() + " STR " + s);
            } else {
                dat.println(d.getMinAddress() + " " + d.getDataType().getName() + " " + String.valueOf(v));
            }
        }
        dat.close();

        // 3. Targeted decompiles
        String[] targets = {
            "0801d14d", // reset/boot
            "0801cae9", // systick
            "08000ed0", // key scanner
            "0800055c", // event handler
            "08015224", // display routine
            "0800d5bc", // mode/screen setter
            "08004040", // BK48xx read
            "08000698", // BK48xx write
            "0801d19d", // vector-table reader
            "0800a05c", "0800e82c", "0801aa4c" // prior rea targets
        };
        File dd = new File(out, "decomp");
        dd.mkdirs();
        DecompInterface di = new DecompInterface();
        di.openProgram(p);
        for (String t : targets) {
            try {
                Address a = p.getAddressFactory().getDefaultAddressSpace().getAddress("0x" + t);
                Function f = p.getFunctionManager().getFunctionAt(a);
                String name = (f != null) ? f.getName() : "sub_" + t;
                DecompileResults r;
                if (f != null) r = di.decompileFunction(f, 60, TaskMonitor.DUMMY);
                else r = di.decompileFunction(null, 60, TaskMonitor.DUMMY);
                PrintWriter pw = new PrintWriter(new File(dd, name + "_" + t + ".c"));
                if (r != null && r.getDecompiledFunction() != null)
                    pw.println(r.getDecompiledFunction().getC());
                else
                    pw.println("// decompile failed for " + t);
                pw.close();
            } catch (Exception e) {
                PrintWriter pw = new PrintWriter(new File(dd, "FAIL_" + t + ".txt"));
                pw.println(e.toString());
                pw.close();
            }
        }
        di.dispose();

        // 4. References TO branding strings / vector slots / key addrs
        String[] watch = {"0801b1ab", "0801b414", "0801b466", "0801bcfa",
                          "08000000", "08000004", "08018e5a", "0801a126"};
        PrintWriter xr = new PrintWriter(new File(out, "xrefs_watch.txt"));
        for (String t : watch) {
            Address a = p.getAddressFactory().getDefaultAddressSpace().getAddress("0x" + t);
            xr.println("== refs to " + t + " ==");
            ReferenceIterator ri = p.getReferenceManager().getReferencesTo(a);
            while (ri.hasNext()) {
                Reference r = ri.next();
                xr.println("  " + r.getFromAddress() + " " + r.getReferenceType());
            }
        }
        xr.close();

        // 5. Functions CSV (self-contained)
        PrintWriter fw = new PrintWriter(new File(out, "functions2.csv"));
        fw.println("address,name,size,callers,called");
        List<Function> funcs = new ArrayList<>();
        for (Function f : p.getFunctionManager().getFunctions(true)) funcs.add(f);
        funcs.sort(Comparator.comparing(f -> f.getEntryPoint()));
        for (Function f : funcs) {
            fw.println(f.getEntryPoint() + "," + f.getName() + ","
                + f.getBody().getNumAddresses() + ","
                + f.getCallingFunctions(monitor).size() + ","
                + f.getCalledFunctions(monitor).size());
        }
        fw.close();
        println("functions: " + funcs.size());
        println("ExportRewrite done -> " + out.getAbsolutePath());
    }
}

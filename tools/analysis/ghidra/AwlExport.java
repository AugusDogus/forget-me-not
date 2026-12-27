// Emit local, non-matching C pseudocode. Keep branches the optimizer considers dead.
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.listing.FlowOverride;
import ghidra.program.model.listing.Function;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.*;

public class AwlExport extends GhidraScript {
    private DecompInterface open(boolean eliminate) {
        DecompileOptions options = new DecompileOptions();
        options.grabFromProgram(currentProgram);
        options.setEliminateUnreachable(eliminate);
        DecompInterface d = new DecompInterface();
        d.setOptions(options);
        d.toggleCCode(true);
        d.toggleSyntaxTree(false);
        d.openProgram(currentProgram);
        return d;
    }

    @Override
    public void run() throws Exception {
        Path out = Path.of(getScriptArgs()[0]);
        int threads = Integer.parseInt(getScriptArgs()[1]);
        Files.createDirectories(out);
        Queue<Function> queue = new ConcurrentLinkedQueue<>();
        // Automatic analysis can split Reset at an internal branch and trim
        // the terminal nop from an OS vector. AwlSigs removed the extra entries.
        var manager = currentProgram.getFunctionManager();
        int restored = 0;
        for (String row : Files.readAllLines(Path.of(getScriptArgs()[2]))) {
            String[] fields = row.split("\t", 4);
            if (fields[0].equals("address")) continue;
            var start = toAddr(Long.decode(fields[0]));
            var range = new AddressSet(start, start.add(Long.decode(fields[2]) - 1));
            Function f = manager.getFunctionAt(start);
            if (f == null) throw new IllegalStateException("Missing function at " + start);
            if (!f.getBody().hasSameAddresses(range)) {
                f.setBody(range);
                // Shared Return Calls can turn a jump to a split-off block
                // into a tail call. Restoring the body alone leaves it in place.
                for (var ins : currentProgram.getListing().getInstructions(range, true)) {
                    if (ins.getFlowOverride() != FlowOverride.CALL_RETURN) continue;
                    var targets = ins.getDefaultFlows();
                    if (targets != null && targets.length == 1 && range.contains(targets[0])) {
                        ins.setFlowOverride(FlowOverride.NONE);
                    }
                }
                ++restored;
            }
            queue.add(f);
        }
        println("Restored " + restored + " function boundaries after analysis");
        int total = queue.size();
        Queue<String> errors = new ConcurrentLinkedQueue<>();
        ExecutorService pool = Executors.newFixedThreadPool(threads);
        List<Future<?>> workers = new ArrayList<>();
        for (int i = 0; i < threads; i++) {
            workers.add(pool.submit(() -> {
                DecompInterface full = open(false), simplified = open(true);
                try {
                    for (Function f; (f = queue.poll()) != null; ) {
                        String addr = f.getEntryPoint().toString().toLowerCase();
                        DecompileResults r = full.decompileFunction(f, 60, monitor);
                        if (!r.decompileCompleted() || r.getDecompiledFunction() == null) {
                            r = simplified.decompileFunction(f, 60, monitor);
                        }
                        if (!r.decompileCompleted() || r.getDecompiledFunction() == null) {
                            errors.add(addr + "\t" + r.getErrorMessage().strip().replace('\n', ' '));
                            continue;
                        }
                        String header = "// Ghidra pseudocode, unverified. 0x" + addr + " "
                                + f.getName() + ", " + f.getBody().getNumAddresses() + " bytes\n";
                        Files.writeString(out.resolve(addr + ".c"), header + r.getDecompiledFunction().getC());
                    }
                } finally {
                    full.dispose();
                    simplified.dispose();
                }
                return null;
            }));
        }
        pool.shutdown();
        for (Future<?> worker : workers) worker.get();
        Files.write(out.resolveSibling("errors.tsv"), errors);
        println("Exported " + (total - errors.size()) + " of " + total + " functions");
    }
}

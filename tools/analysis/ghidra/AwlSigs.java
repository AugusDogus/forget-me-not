// Apply the register analysis after Ghidra's automatic analysis.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;
import java.nio.file.*;
import java.util.*;

public class AwlSigs extends GhidraScript {
    @Override
    public void run() throws Exception {
        FunctionManager fm = currentProgram.getFunctionManager();
        Set<Long> entries = new HashSet<>();
        for (String row : Files.readAllLines(Path.of(getScriptArgs()[0]))) {
            String[] fields = row.split("\t");
            if (fields[0].equals("address")) continue;
            var a = toAddr(Long.decode(fields[0]));
            entries.add(a.getOffset());
            Function f = fm.getFunctionAt(a);
            if (f == null) throw new IllegalStateException("Missing function at " + a);
            if (fields[5].equals("1")) {
                f.setVarArgs(true);
                continue;
            }
            if (fields[1].startsWith("__save_gpr") || fields[1].startsWith("__restore_gpr")) continue;
            List<Variable> params = new ArrayList<>();
            for (int i = 0; i < Integer.parseInt(fields[2]); i++) {
                params.add(new ParameterImpl(null, Undefined4DataType.dataType, currentProgram));
            }
            if (!fields[3].equals("-")) {
                for (char t : fields[3].toCharArray()) {
                    DataType type = t == 'f' ? FloatDataType.dataType : DoubleDataType.dataType;
                    params.add(new ParameterImpl(null, type, currentProgram));
                }
            }
            DataType result = switch (fields[4]) {
                case "s64" -> LongLongDataType.dataType;
                case "u32" -> UnsignedIntegerDataType.dataType;
                case "i" -> Undefined4DataType.dataType;
                case "f" -> FloatDataType.dataType;
                default -> DataType.DEFAULT;
            };
            f.updateFunction("__stdcall", new ReturnParameterImpl(result, currentProgram), params,
                    Function.FunctionUpdateType.DYNAMIC_STORAGE_FORMAL_PARAMS, true, SourceType.ANALYSIS);
        }
        List<Function> extra = new ArrayList<>();
        for (Function f : fm.getFunctions(true)) {
            if (!entries.contains(f.getEntryPoint().getOffset())) extra.add(f);
        }
        for (Function f : extra) fm.removeFunction(f.getEntryPoint());
        println("Signatures applied, removed " + extra.size() + " inferred functions");
    }
}

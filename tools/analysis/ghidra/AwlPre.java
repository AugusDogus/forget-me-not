// Configure the USA revision 0 Gekko register context and import the DTK boundaries.
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;
import java.math.BigInteger;
import java.nio.file.*;
import java.util.*;

public class AwlPre extends GhidraScript {
    @Override
    public void run() throws Exception {
        var options = getCurrentAnalysisOptionsAndValues(currentProgram);
        for (String option : new String[] {"Demangler GNU", "Demangler Microsoft", "DWARF",
                "Aggressive Instruction Finder", "Decompiler Parameter ID", "GCC Exception Handlers",
                "ASCII Strings"}) {
            if (options.containsKey(option)) setAnalysisOption(currentProgram, option, "false");
        }
        ProgramContext context = currentProgram.getProgramContext();
        AddressSet text = new AddressSet();
        for (var block : currentProgram.getMemory().getBlocks()) {
            if (!block.isExecute()) continue;
            Address start = block.getStart(), end = block.getEnd();
            text.add(start, end);
            context.setValue(currentProgram.getRegister("r2"), start, end, BigInteger.valueOf(0x80351E40L));
            context.setValue(currentProgram.getRegister("r13"), start, end, BigInteger.valueOf(0x8034E9C0L));
            // __OSPSInit sets GQR0 to zero. Paired singles using qr0 are unquantized.
            context.setValue(currentProgram.getRegister("GQR0"), start, end, BigInteger.ZERO);
            var unquantized = currentProgram.getRegister("awlQrZero");
            if (unquantized != null) context.setValue(unquantized, start, end, BigInteger.ONE);
        }
        clearListing(text);
        // The bundled SLEIGH language expands these calls to stack loads/stores.
        // External GameCubeLoader installations may lack the extra context fields.
        var action = currentProgram.getRegister("awlSave");
        var first = currentProgram.getRegister("awlFirst");
        if (action != null && first != null) {
            List<String> calls = Files.readAllLines(Path.of(getScriptArgs()[2]));
            for (String call : calls) {
                String[] fields = call.split("\t");
                Address pc = toAddr(Long.decode(fields[0]));
                int operation = switch (fields[1]) {
                    case "save" -> 1;
                    case "rest" -> 2;
                    case "savef" -> 3;
                    case "restf" -> 4;
                    default -> throw new IllegalArgumentException("Unknown frame helper " + call);
                };
                context.setValue(action, pc, pc, BigInteger.valueOf(operation));
                context.setValue(first, pc, pc, new BigInteger(fields[2]));
            }
            println("Modeled " + calls.size() + " register helper calls");
        }
        new DisassembleCommand(text, text, false).applyTo(currentProgram, monitor);

        // The ELF loader also creates functions. Replace those with the exact ranges.
        FunctionManager fm = currentProgram.getFunctionManager();
        List<Address> old = new ArrayList<>();
        for (Function f : fm.getFunctions(true)) old.add(f.getEntryPoint());
        for (Address address : old) fm.removeFunction(address);
        List<String> rows = Files.readAllLines(Path.of(getScriptArgs()[0]));
        for (String row : rows.subList(1, rows.size())) {
            String[] fields = row.split("\t");
            Address a = toAddr(Long.decode(fields[0]));
            AddressSet body = new AddressSet(a, a.add(Long.decode(fields[2]) - 1));
            fm.createFunction(fields[1], a, body, SourceType.IMPORTED);
        }
        println("Functions imported: " + fm.getFunctionCount());
        for (String row : Files.readAllLines(Path.of(getScriptArgs()[1]))) {
            String[] fields = row.split("\t");
            Address a = toAddr(Long.decode(fields[0]));
            int size = Integer.parseInt(fields[2]);
            if (!fields[3].startsWith("lbl_")) createLabel(a, fields[3], true, SourceType.IMPORTED);
            if (fields[1].equals("-")) continue;
            DataType type = fields[1].equals("float") ? FloatDataType.dataType
                    : fields[1].equals("double") ? DoubleDataType.dataType : StringDataType.dataType;
            int count = fields[1].equals("string") ? 1 : size / type.getLength();
            if (count == 0) continue;
            if (count > 1) type = new ArrayDataType(type, count, type.getLength());
            clearListing(a, a.add(size - 1));
            currentProgram.getListing().createData(a, type, size);
        }
    }
}

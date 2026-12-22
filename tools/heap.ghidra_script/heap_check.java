//@cs
import ghidra.app.script.GhidraScript;

public class HeapCheck extends GhidraScript {
    @Override
    public void run() throws Exception {
        Runtime rt = Runtime.getRuntime();
        println("HEAPCHECK maxMB=" + (rt.maxMemory() >> 20)
              + " totalMB=" + (rt.totalMemory() >> 20)
              + " freeMB=" + (rt.freeMemory() >> 20));
    }
}
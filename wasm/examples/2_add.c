#include <stddef.h>

int add(int a, int b)
{
    // some memory-related undocumented instrinsics
    size_t extra = __builtin_wasm_memory_size(0); // __builtin_wasm_memory_grow
    
    *(volatile int*)(0) = 0; // this is fine in wasm, besides the fact that we override whatever int was at address 0
    // we can introduce checks for this with these flags: -fsanitize=undefined -fsanitize-trap
    
    int result = a + b + 2 + extra;
    return result;
}

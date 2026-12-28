// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static float vt_f(uint8_t* o, const char* fn)
{
    uint8_t* f = de_method(o, fn);
    if (!f)
        return -999.f;
    uint8_t p[64] = {0};
    o_PE(o, f, p);
    return *(float*)(p + *(uint16_t*)(f + 0xB8));
}

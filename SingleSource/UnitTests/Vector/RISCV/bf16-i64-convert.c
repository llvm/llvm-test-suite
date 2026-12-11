// Test that vector i64 -> bf16 is rounded once, not converted through f32
// (which would round twice). See
// https://github.com/llvm/llvm-project/issues/235612.
#include <stdio.h>

typedef long long v4l __attribute__((ext_vector_type(4)));
typedef __bf16 v4bf __attribute__((ext_vector_type(4)));

__attribute__((noinline)) v4bf convert(v4l *p) {
  return __builtin_convertvector(*p, v4bf);
}

int main(void) {
  // 16842753 = 2^24 + 2^16 + 1 lies just above a bf16 midpoint; converting
  // through f32 first yields 0x4b80 instead of the correctly rounded 0x4b81.
  // 0x0101000000000001 = 2^56 + 2^48 + 1 exceeds f64's 53-bit precision and
  // needs the round-to-odd i64 -> f64 path.
  v4l b = {16842753, 0x0101000000000001LL, -16842753, 1};
  unsigned short expected[4] = {0x4b81, 0x5b81, 0xcb81, 0x3f80};
  v4bf r = convert(&b);
  unsigned short out[4];
  __builtin_memcpy(out, &r, sizeof(out));
  int bad = 0;
  for (int i = 0; i < 4; i++)
    bad |= out[i] != expected[i];
  if (bad)
    printf("MISCOMPILE: got %04x %04x %04x %04x, want %04x %04x %04x %04x\n",
           out[0], out[1], out[2], out[3],
           expected[0], expected[1], expected[2], expected[3]);
  return bad;
}

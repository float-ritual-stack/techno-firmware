/* SPDX-License-Identifier: MPL-2.0 */
/* studies/obj.c - the study alone, as a device build would compile it (make study-check): every function it offers is
 * called here with values the compiler cannot see through, so its code is emitted and `nm -u` sees what it links
 * (nothing, on the FM-1: no libm, no libc), and -fstack-usage sees its frames. Built with the core's warnings as errors. */
#include <stdint.h>
#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)
#define F(x) CAT(STUDY, x)
#define M(x) CAT(STUDYU, x)
#include STUDY_H

void study_obj(F(_t) *s, float *mem, float *lr, uint32_t n, int p, float v, float sr);
void study_obj(F(_t) *s, float *mem, float *lr, uint32_t n, int p, float v, float sr)
{
    F(_init)(s, (uint32_t)p, mem);
#if M(_HAS_2X)
    F(_init_sr)(s, (uint32_t)p, mem, sr);
#else
    (void)sr;
#endif
    F(_set)(s, p, v);
#if M(_HAS_TRIGGER)
    F(_trigger)(s, v);
#endif
#if M(_HAS_DRY)
    F(_dry)(s, p);
#endif
    F(_render)(s, lr, n);
}

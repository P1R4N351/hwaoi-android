// The DLSS stand-in left out of the build (-DNX_DLSS=OFF, Gradle -PnxDlss=false): vka_dlss.c (GSR2 / FSR 1 / the encoding copy) and vka_fsr3.c (FSR 3.1) are not compiled
// and these answer for them. Each returns 0 (not done), so a DLSS evaluation the game records falls to the replay's blit (vka_exec.c). A build for a game that never
// evaluates DLSS (Age of Imprisonment: no dlss_standin rows, no DLSS evaluation in its traces) needs none of it.
#if defined(__ANDROID__) && defined(NX_DLSS_OFF)
#include "vka.h"
int vka_dlss_fsr3(VkCommandBuffer cb, vka_img *src, VkFormat sfmt, vka_img *dst, int enc, vka_img *depth, vka_img *motion, const p_dlss_t2t *o) {
    (void)cb; (void)src; (void)sfmt; (void)dst; (void)enc; (void)depth; (void)motion; (void)o; return 0; }
int vka_dlss_run(VkCommandBuffer cb, const p_dlss *o, int mode, vka_img *s, uint32_t sl, VkFormat sfmt, int sx, int sy, int iw, int ih, vka_img *d, uint32_t dl, int enc, int dx, int dy, int ow, int oh) {
    (void)cb; (void)o; (void)mode; (void)s; (void)sl; (void)sfmt; (void)sx; (void)sy; (void)iw; (void)ih; (void)d; (void)dl; (void)enc; (void)dx; (void)dy; (void)ow; (void)oh;
    static int once; if (!once++) VLOG("DLSS stand-in: not in this build (NX_DLSS=OFF): a blit scales the picture"); return 0; }
int vka_dlss_scale(VkCommandBuffer cb, VkImageView in, int sx, int sy, int iw, int ih, uint32_t tw, uint32_t th, vka_img *d, uint32_t dl, int dx, int dy, int ow, int oh, int enc) {
    (void)cb; (void)in; (void)sx; (void)sy; (void)iw; (void)ih; (void)tw; (void)th; (void)d; (void)dl; (void)dx; (void)dy; (void)ow; (void)oh; (void)enc; return 0; }
int vka_dlss_ready(void) { return 0; }
#endif

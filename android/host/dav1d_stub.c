// dav1d left out of the build (-DNX_DAV1D=OFF, Gradle -PnxDav1d=false): the entry points dm/host/hle_movie_av1.c calls, with nothing behind them. dav1d_open fails,
// so a stream that would decode on the CPU is refused (hle_movie_av1.c logs "[RED] movie: dav1d could not be opened") and its decoder reports the failure to the game.
// AV1 on the phone's hardware decoder (MediaCodec) is unchanged. A build for a game whose movies are not AV1 (Age of Imprisonment: VP9 only, libvpx) needs no dav1d.
#include <errno.h>
#include <string.h>
#include <android/log.h>
#include "dav1d/dav1d.h"

static void off(void) { static int once; if (!once++) __android_log_print(ANDROID_LOG_INFO, "nxnative", "[dm] [movie] AV1: dav1d is not in this build (NX_DAV1D=OFF): only the hardware decoder plays AV1"); }

const char *dav1d_version(void) { return "not in this build"; }
void dav1d_default_settings(Dav1dSettings *s) { memset(s, 0, sizeof *s); }
int dav1d_open(Dav1dContext **c_out, const Dav1dSettings *s) { (void)s; if (c_out) *c_out = NULL; off(); return DAV1D_ERR(ENOSYS); }
int dav1d_send_data(Dav1dContext *c, Dav1dData *in) { (void)c; (void)in; return DAV1D_ERR(ENOSYS); }
int dav1d_get_picture(Dav1dContext *c, Dav1dPicture *out) { (void)c; (void)out; return DAV1D_ERR(ENOSYS); }
void dav1d_close(Dav1dContext **c_out) { if (c_out) *c_out = NULL; }
void dav1d_flush(Dav1dContext *c) { (void)c; }
void dav1d_picture_unref(Dav1dPicture *p) { if (p) memset(p, 0, sizeof *p); }
uint8_t *dav1d_data_create(Dav1dData *data, size_t sz) { (void)sz; if (data) memset(data, 0, sizeof *data); return NULL; }
void dav1d_data_unref(Dav1dData *data) { if (data) memset(data, 0, sizeof *data); }

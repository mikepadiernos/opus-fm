// SPDX-License-Identifier: GPL-3.0-or-later

// A stand-in for libmpv without any of its functions, for
// mpvloadfailuretest: loading it succeeds, but resolving mpv_create fails,
// as with a broken or incompatible libmpv.

extern "C" __attribute__((visibility("default"))) int opusfm_fake_mpv()
{
    return 0;
}

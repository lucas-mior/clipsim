// Copyright 2018 Ulf Adams
//
// The contents of this file may be used under the terms of the Apache License,
// Version 2.0.
//
//    (See accompanying file LICENSE-Apache or copy at
//     http://www.apache.org/licenses/LICENSE-2.0)
//
// Alternatively, the contents of this file may be used under the terms of
// the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE-Boost or copy at
//     https://www.boost.org/LICENSE_1_0.txt)
//
// Unless required by applicable law or agreed to in writing, this software
// is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
// KIND, either express or implied.

#if !defined(RYU_H)
#define RYU_H

#include "cbase.h"

#if defined(__cplusplus)
extern "C" {
#endif

enum {
    RYU_D2S_BUFFER_SIZE = 25,
};

int d2s_buffered_n(f64 f, char *result);
void d2s_buffered(f64 f, char *result);
char *d2s(f64 f);

int f2s_buffered_n(float f, char *result);
void f2s_buffered(float f, char *result);
char *f2s(float f);

int d2fixed_buffered_n(f64 d, uint32 precision, char *result);
void d2fixed_buffered(f64 d, uint32 precision, char *result);
char *d2fixed(f64 d, uint32 precision);

int d2exp_buffered_n(f64 d, uint32 precision, char *result);
void d2exp_buffered(f64 d, uint32 precision, char *result);
char *d2exp(f64 d, uint32 precision);

#if defined(__cplusplus)
}
#endif

#endif /* RYU_H */

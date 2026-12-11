/*
 * ***
 * SPDX-FileCopyrightText: 2026 Stagelab Coop SCCL
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileContributor: Ion Reguera <ion@stagelab.coop>
 * ***
 */

/* LD_PRELOAD: decides what happens the moment before libmtcmaster connects its
 * port, which in real life is a race of microseconds. CUEMS_SHIM =
 *   won      another client has just made the same connection
 *   elsewhere another client has connected the port, but to some other port
 *   refused  ALSA refuses, and there is no connection
 * Unset: nothing is changed. */
#define _GNU_SOURCE
#include <alsa/asoundlib.h>
#include <dlfcn.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

typedef int (*subscribe_t)( snd_seq_t *, snd_seq_port_subscribe_t * );

static void other_client_connects( subscribe_t real, const snd_seq_port_subscribe_t *wanted,
                                   int elsewhere )
{
    snd_seq_t *seq;
    snd_seq_port_subscribe_t *mine;
    if ( snd_seq_open( &seq, "default", SND_SEQ_OPEN_DUPLEX, 0 ) < 0 ) abort();
    snd_seq_set_client_name( seq, "shim" );
    snd_seq_port_subscribe_alloca( &mine );
    snd_seq_port_subscribe_copy( mine, wanted );
    if ( elsewhere ) {
        snd_seq_addr_t to;
        to.client = snd_seq_client_id( seq );
        to.port = snd_seq_create_simple_port(
            seq, "in", SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE,
            SND_SEQ_PORT_TYPE_APPLICATION );
        snd_seq_port_subscribe_set_dest( mine, &to );
    }
    if ( real( seq, mine ) < 0 ) abort();
    if ( !elsewhere ) snd_seq_close( seq );  /* the connection outlives its maker */
}

int snd_seq_subscribe_port( snd_seq_t *seq, snd_seq_port_subscribe_t *wanted )
{
    subscribe_t real = (subscribe_t) dlsym( RTLD_NEXT, "snd_seq_subscribe_port" );
    const char *mode = getenv( "CUEMS_SHIM" );
    if ( mode && !strcmp( mode, "won" ) ) other_client_connects( real, wanted, 0 );
    if ( mode && !strcmp( mode, "elsewhere" ) ) {
        other_client_connects( real, wanted, 1 );
        return -EBUSY;
    }
    if ( mode && !strcmp( mode, "refused" ) ) return -EBUSY;
    return real( seq, wanted );
}

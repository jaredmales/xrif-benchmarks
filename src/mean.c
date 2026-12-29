/** \file mean.c
 * \brief Select native MEAN and optional experimental predictors.
 */
#include "benchmark.h"
#include <string.h>

bench_mean_mode bench_mean_method( const char *name, uint32_t *limit )
{
    if( limit )
        *limit = 0;
    if( !strcmp( name, "mean" ) || !strcmp( name, "mean-paeth" ) )
    {
        if( limit )
            *limit = XRIF_MEAN_SIZE_DEFAULT;
        return BENCH_MEAN_NATIVE;
    }
    if( !strncmp( name, "mean-", 5 ) && name[5] >= '0' && name[5] <= '9' )
    {
        uint32_t value = 0;
        for( const char *p = name + 5; *p; ++p )
        {
            if( *p < '0' || *p > '9' || value > ( UINT32_MAX - ( *p - '0' ) ) / 10 )
                return BENCH_MEAN_OFF;
            value = 10 * value + ( *p - '0' );
        }
        if( limit )
            *limit = value;
        return BENCH_MEAN_NATIVE;
    }
#if BENCH_DEVELOPMENT
    return bench_experimental_mean( name, limit );
#else
    return BENCH_MEAN_OFF;
#endif
}

xrif_error_t bench_mean_transfer( bench_session *s, xrif_t id, bool decode )
{
    if( s->m_mean == BENCH_MEAN_NATIVE )
        return decode ? xrif_decode( id ) : xrif_encode( id );

#if BENCH_DEVELOPMENT
    return bench_experimental_transfer( s, id, decode );
#else
    return XRIF_ERROR_NOTIMPL;
#endif
}

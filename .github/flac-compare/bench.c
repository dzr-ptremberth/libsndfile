/* bench FILE s|i|f : best time of 5 to read the whole file, in milliseconds. */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <time.h>

#include <sndfile.h>

static double
now_ms (void)
{	struct timespec t ;

	clock_gettime (CLOCK_MONOTONIC, &t) ;
	return t.tv_sec * 1e3 + t.tv_nsec / 1e6 ;
}

int
main (int argc, char **argv)
{	static union { short s [8192] ; int i [8192] ; float f [8192] ; } buf ;
	double best = 1e18 ;

	if (argc != 3)
		return 2 ;

	for (int rep = 0 ; rep < 5 ; rep++)
	{	SF_INFO info = { 0 } ;
		double start = now_ms () ;
		SNDFILE *file = sf_open (argv [1], SFM_READ, &info) ;
		sf_count_t count ;

		if (file == NULL)
			return 1 ;

		do
		{	switch (argv [2][0])
			{	case 's' : count = sf_read_short (file, buf.s, 8192) ; break ;
				case 'i' : count = sf_read_int (file, buf.i, 8192) ; break ;
				default : count = sf_read_float (file, buf.f, 8192) ; break ;
				} ;
			}
		while (count > 0) ;

		sf_close (file) ;
		if (now_ms () - start < best)
			best = now_ms () - start ;
		} ;

	printf ("%.1f\n", best) ;
	return 0 ;
}

/*
** Prints a hash of everything read from a FLAC file: all four read types,
** normalisation on and off, random read sizes and seeks. Two builds of
** libsndfile that decode alike print the same line.
*/
#include <stdio.h>
#include <stdlib.h>

#include <sndfile.h>

static unsigned long long hash = 14695981039346656037ull ;

static void
add (const void *data, size_t len)
{	const unsigned char *bytes = data ;

	while (len --)
		hash = (hash ^ *bytes ++) * 1099511628211ull ;
}

int
main (int argc, char **argv)
{	static union { short s [80000] ; int i [80000] ; float f [80000] ; double d [80000] ; } buf ;
	static const size_t width [4] = { sizeof (short), sizeof (int), sizeof (float), sizeof (double) } ;

	if (argc != 2)
		return 2 ;

	for (int pass = 0 ; pass < 3 ; pass++)
		for (int norm = 0 ; norm < 2 ; norm++)
			for (int type = 0 ; type < 4 ; type++)
			{	SF_INFO info = { 0 } ;
				SNDFILE *file = sf_open (argv [1], SFM_READ, &info) ;
				sf_count_t count ;
				int reads = 0 ;

				if (file == NULL)
				{	fprintf (stderr, "%s : %s\n", argv [1], sf_strerror (NULL)) ;
					return 1 ;
					} ;

				sf_command (file, SFC_SET_NORM_FLOAT, NULL, norm) ;
				sf_command (file, SFC_SET_NORM_DOUBLE, NULL, norm) ;
				srand (pass * 4 + type) ;

				do
				{	/* Reads much smaller than, around and much larger than a FLAC block. */
					int frames = 1 + rand () % (pass == 0 ? 3 : pass == 1 ? 700 : 9000) ;
					sf_count_t want = (sf_count_t) frames * info.channels ;

					switch (type)
					{	case 0 : count = sf_read_short (file, buf.s, want) ; break ;
						case 1 : count = sf_read_int (file, buf.i, want) ; break ;
						case 2 : count = sf_read_float (file, buf.f, want) ; break ;
						default : count = sf_read_double (file, buf.d, want) ; break ;
						} ;

					add (&buf, count * width [type]) ;
					add (&count, sizeof (count)) ;
					reads ++ ;

					if (pass == 2 && reads % 5 == 0 && reads < 100)
					{	sf_count_t where = sf_seek (file, rand () % info.frames, SEEK_SET) ;
						add (&where, sizeof (where)) ;
						} ;
					}
				while (count > 0 && (pass > 0 || reads < 5000)) ;

				sf_close (file) ;
				} ;

	printf ("%016llx\n", hash) ;
	return 0 ;
}

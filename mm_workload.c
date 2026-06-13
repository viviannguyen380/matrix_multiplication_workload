//read-in source code from https://math.nist.gov/MatrixMarket/mmio/c/example_read.c
#include <stdio.h>
#include <stdlib.h>
#include "mmio.h"
#include <omp.h>
#include <string.h>

int main(int argc, char *argv[])
{
	//M N are dimensions,
	int ret_code;
	MM_typecode matcode;
	FILE *f= NULL;
	int M, N, nz;
	int i, *I, *J;
	double *val;


	if (argc < 4)
	{
		fprintf(stderr, "Usage: %s [martix-market-filename]\n", argv[0]);

		exit(1);
	}
	else
	{
		if ((f = fopen(argv[1], "r")) == NULL)
			exit(1);
	}


	int iterations= atoi(argv[2]);
	int threads=atoi(argv[3]);
	fprintf(stderr, "Number of iterations: %s\n",argv[2]);
	if (iterations <=0) {
		printf("Iterations must be at least 1\n");
		exit(1);
	}
	if (threads <=0) {
		printf("Threads must be at least 1");
		exit(1);
	}
	if (mm_read_banner(f, &matcode) != 0)
	{
		printf("Could not process Matrix Market banner.\n");
		exit(1);
	}


	/*  This is how one can screen matrix types if their application */
	/*  only supports a subset of the Matrix Market data types.      */

	if (mm_is_complex(matcode) && mm_is_matrix(matcode) &&
	        mm_is_sparse(matcode) )
	{
		printf("Sorry, this application does not support ");
		printf("Market Market type: [%s]\n", mm_typecode_to_str(matcode));
		exit(1);
	}

	/* find out size of sparse matrix .... */

	if ((ret_code = mm_read_mtx_crd_size(f, &M, &N, &nz)) !=0)
		exit(1);


	/* reseve memory for matrices */

	I = (int *) malloc(nz * sizeof(int));
	J = (int *) malloc(nz * sizeof(int));
	val = (double *) malloc(nz * sizeof(double));


	/* NOTE: when reading in doubles, ANSI C requires the use of the "l"  */
	/*   specifier as in "%lg", "%lf", "%le", otherwise errors will occur */
	/*  (ANSI C X3.159-1989, Sec. 4.9.6.2, p. 136 lines 13-15)            */

	for (i=0; i<nz; i++)
	{
		fscanf(f, "%d %d %lg\n", &I[i], &J[i], &val[i]);
		I[i]--;  /* adjust from 1-based to 0-based */
		J[i]--;
	}

	if (f !=stdin) fclose(f);

	/************************/
	/* now write out matrix */
	/************************/

	mm_write_banner(stdout, matcode);
	mm_write_mtx_crd_size(stdout, M, N, nz);

	printf("Read successful!\n");
	//double* A=calloc((size_t)M*N,sizeof(double));
	//a column matrix to multiply by A
	double* B=calloc((size_t)N,sizeof(double));
//      here let's see if we can read 2 matricies
//      for (i=0; i<nz; i++) {
//              A[I[i]*N+J[i]]=val[i];
//      }
	//assign B to arbitrary values
	for(i=0; i<N; i++) {
		B[i]=(double)i;
	}
	//result of multiplicaton will be stored in C
	double*C=calloc((size_t)M,sizeof(double));


//If you want to read the matrix
//UNCOMMENT HERE
	// for (i=0; i<10; i++){
	//     printf("Reading original\n");
	//     printf("%d, %d, %g", I[i]+1, J[i]+1, val[i]);
	//     printf("Reading read in one\n");
	//     printf("%d, %d, %g",I[i]+1, J[i]+1, A[I[i]*N+J[i]]=val[i]);
	// }
//UNCOMMENT END

	omp_set_dynamic(0);
	omp_set_num_threads(threads);



	printf("Threads requested: %d\n",threads);
	printf("Assign successful!\n");


	double* C_local_vals=(double*) calloc((size_t)threads
	                                      * (size_t)M, sizeof(double));

	#pragma omp parallel
	{
		int t_id=omp_get_thread_num();

		double* C_local = C_local_vals + (size_t)t_id * (size_t)M;

		memset(C_local, 0, (size_t)M * sizeof(double));
		for (int ii=0; ii<iterations; ii++) {

			#pragma omp for schedule(dynamic,1024)
			for (i=0; i<nz; i++) {
				//the col of A tells you which entry in B to look in
				int row=I[i];
				int col=J[i];
				C_local[row]+= val[i]*B[col];
			}

		}

	}
	//reduction
	#pragma omp parallel for schedule(static)
	for (int j=0; j<M; j++) {
		double sum=0.0;
		for (int k=0; k< threads; k++) {
			sum+=C_local_vals[(size_t)k*(size_t)M+(size_t)j];
		}
		C[j]=sum;
	}

	free(C_local_vals);

	double sum_confirm=0;
	for (int l=0; l<M; l++) {
		sum_confirm+=C[l];
	}
	printf("Confirming sum of entries: %.6f \n",sum_confirm);
	printf("Success!\n");

	free(I);
	free(J);
	free(val);
	free(B);
	free(C);


	return 0;

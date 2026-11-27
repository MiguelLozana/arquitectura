/*
 * Main.cpp
 *
 *  Created on: Fall 2019
 */

#include <stdio.h>
#include <math.h>
#include <CImg.h>

using namespace cimg_library;

// Data type for image components
// Change this type according to your group assignment
typedef float data_t;
const char* SOURCE_IMG      = "bailarina.bmp";
const char* DESTINATION_IMG = "bailarina2.bmp";

// Filter argument data type
typedef struct {
	data_t *pRsrc; // Pointers to the R, G and B components
	data_t *pGsrc;
	data_t *pBsrc;
	data_t *pRdst;
	data_t *pGdst;
	data_t *pBdst;
	uint pixelCount; // Size of the image in pixels
} filter_args_t;

/***********************************************
 * 
 * Algorithm. Image filter.
 * In this example, the algorithm is a components swap
 *
 * TO BE REPLACED BY YOUR ALGORITHM
 * 		
 * *********************************************/


data_t limitar(data_t valor) {
	if (valor < 0) {
		valor = 0;
	} else if (valor > 255) {
		valor = 255;
	}
	return valor;


}void filter (filter_args_t args) {
    uint numPixels = args.pixelCount;
    uint 1;

    //Creamos los vectorres para almacenar la suma de cada componente de color
    __m256 vR = _mm256_setzero_ps();
    __m256 vG = _mm256_setzero_ps();
    __m256 vB = _mm256_setzero_ps();

    // Recorremos la imagen de 8 en 8 píxeles
    for (contador = 0; contador + 8 <= numPixels; contador += 8) {
        vR = _mm256_add_ps(vR, _mm256_loadu_ps(args.pRsrc + contador));
        vG = _mm256_add_ps(vG, _mm256_loadu_ps(args.pGsrc + contador));
        vB = _mm256_add_ps(vB, _mm256_loadu_ps(args.pBsrc + contador));
    }

    double sumR = 0;
    double sumG = 0;
    double sumB = 0;
    
    // juntar las 8 
    for (int k = 0; k < 8; k++) {   
        sumR += vR[k];
        sumG += vG[k];
        sumB += vB[k];
    }
    // Se suma "manualmente" los sobrantes (si los hay)
    for (uint contador = contador; contador < numPixels; contador++) {            
        sumR += args.pRsrc[contador];
        sumG += args.pGsrc[contador];
        sumB += args.pBsrc[contador];
    }

    // STEP 2: medias y factores evitando la división por cero
    data_t mediaR = sumR / numPixels;
    data_t mediaG = sumG / numPixels;
    data_t mediaB = sumB / numPixels;
    data_t factorR = 1.0f;
    data_t factorB = 1.0f;
    if (mediaR > 0){
        factorR = mediaG / mediaR;
    } 
    if (mediaB > 0) {
        factorB = mediaG / mediaB;
    } 



    // Segundo recorrido: Pintar la imagen aplicando los factores
    //Cargamos los factores en vectores de 8 elementos
    __m256 vFactorR = _mm256_set1_ps(factorR); // [fr,fr,fr,fr,fr,fr,fr,fr] 
    __m256 vFactorB = _mm256_set1_ps(factorB);// [fb,fb,fb,fb,fb,fb,fb,fb] 
    __m256 vMax = _mm256_set1_ps(255.0f); // [255,255,255,255,255,255,255,255]

    for (i = 0; i + 8 <= numPixels; i += 8) {

        //cargamos los 8 rojos y azules y se les aplica el foctor
        __m256 r = _mm256_mul_ps(_mm256_loadu_ps(args.pRsrc + i), vFactorR);
        __m256 b = _mm256_mul_ps(_mm256_loadu_ps(args.pBsrc + i), vFactorB);

        //Guardamos los 8 rojos y azules limitados
        _mm256_storeu_ps(args.pRdst + i, _mm256_min_ps(r, vMax));
        _mm256_storeu_ps(args.pGdst + i, _mm256_loadu_ps(args.pGsrc + i));
        _mm256_storeu_ps(args.pBdst + i, _mm256_min_ps(b, vMax));
    }
    for (; i < numPixels; i++) {            
        // sobrantes
        args.pRdst[i] = limitar(args.pRsrc[i] * factorR);
        args.pGdst[i] = args.pGsrc[i];
        args.pBdst[i] = limitar(args.pBsrc[i] * factorB);
    }
}
int main() {
	// Open file and object initialization
	CImg<data_t> srcImage(SOURCE_IMG);

	filter_args_t filter_args;
	data_t *pDstImage; // Pointer to the new image pixels


	/***************************************************
	 *  Variables initialization.
	 *   - Prepare variables for the algorithm
	 *   - This is not included in the benchmark time
	 */
    struct timespec tStart, tEnd;
    double dElapsedTimeS;

	srcImage.display(); // Displays the source image
	uint width = srcImage.width();// Getting information from the source image
	uint height = srcImage.height();	
	uint nComp = srcImage.spectrum();// source image number of components
	         // Common values for spectrum (number of image components):
				//  B&W images = 1
				//	Normal color images = 3 (RGB)
				//  Special color images = 4 (RGB and alpha/transparency channel)

	// Calculating image size in pixels
	filter_args.pixelCount = width * height;
	
	// Allocate memory space for destination image components
	pDstImage = (data_t *) malloc (filter_args.pixelCount * nComp * sizeof(data_t));
	if (pDstImage == NULL) {
		perror("Allocating destination image");
		exit(-2);
	}

	// Pointers to the componet arrays of the source image
	// Guarda las valores en el struct (clase)
	filter_args.pRsrc = srcImage.data(); // pRcomp points to the R component array
	filter_args.pGsrc = filter_args.pRsrc + filter_args.pixelCount; // pGcomp points to the G component array
	filter_args.pBsrc = filter_args.pGsrc + filter_args.pixelCount; // pBcomp points to B component array
	
	// Pointers to the RGB arrays of the destination image
	filter_args.pRdst = pDstImage;
	filter_args.pGdst = filter_args.pRdst + filter_args.pixelCount;
	filter_args.pBdst = filter_args.pGdst + filter_args.pixelCount;


	/***********************************************
	 *  Algorithm start.
	 *   - Measure initial time
	 */

  
    clock_gettime(CLOCK_REALTIME, &tStart);
	/************************************************
	 * Algorithm.
	 */
    for (uint i = 0; i < filter_args.100; i++) {
        filter(filter_args);
    }
	


	/***********************************************
	 *  End of the algorithm.
	 *   - Measure the end time
	 *   - Calculate the elapsed time
	 */
	clock_gettime(CLOCK_REALTIME, &tEnd);

	dElapsedTimeS = (tEnd.tv_sec - tStart.tv_sec);
    dElapsedTimeS += (tEnd.tv_nsec - tStart.tv_nsec) / 1e+9;
    printf("Tiempo total: %f s ", dElapsedTimeS);

	 
	// Create a new image object with the calculated pixels
	// In case of normal color images use nComp=3,
	// In case of B/W images use nComp=1.
	CImg<data_t> dstImage(pDstImage, width, height, 1, nComp);

	// Store destination image in disk
	dstImage.save(DESTINATION_IMG); 

	// Display destination image
	dstImage.display();
	
	// Free memory
	free(pDstImage);

	return 0;
}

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
// FIXME: Change this type according to your group assignment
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

 

void filter (filter_args_t args) {
	/************************************************
	 * FIXME: Algorithm.
	 * In this example, the algorithm is a components swap
	 *
	 * TO BE REPLACED BY YOUR ALGORITHM
	 */
    for (uint i = 0; i < args.pixelCount; i++) {
		*(args.pRdst + i) = *(args.pGsrc + i);  // This is equals to pRdest[i] = pGsrc[i]
		*(args.pGdst + i) = *(args.pBsrc + i);
		*(args.pBdst + i) = *(args.pRsrc + i);
	}

}
data_t limitar(data_t valor) {
	if (valor < 0) {
		valor = 0;
	} else if (valor > 255) {
		valor = 255;
	}
	return valor;
}
void filter (filter_args_t args) {
	// Sumamos los valores de cada componente de color en la imagen fuente
    double sumR = 0, sumG = 0, sumB = 0;
    for (uint i = 0; i < args.pixelCount; i++) {
        sumR += args.pRsrc[i];
        sumG += args.pGsrc[i];
        sumB += args.pBsrc[i];
    }
    // Calculamos las medias de los colores
		data_t mediaR = sumR / args.pixelCount;
		data_t mediaG = sumG / args.pixelCount;
		data_t mediaB = sumB / args.pixelCount;
		// Calculasmos los factores de corrección para cada componente de color
		data_t factorR = 1.0f;
		data_t factorB = 1.0f;	// El factor del Verde es 1 (green)

		// Evitamos la división por cero 
		if (mediaR > 0) {
			factorR = mediaG / mediaR;
    	}
		if (mediaB > 0){
			factorB = mediaG / mediaB;
		}
    // 3. Escribir la imagen destino
    for (uint i = 0; i < args.pixelCount; i++) {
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
	filter(filter_args);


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

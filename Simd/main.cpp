/*
 * Main.cpp
 *
 * Created on: Fall 2019
 */

#include <stdio.h>
#include <math.h>
#include <time.h>        // Necesario para clock_gettime y timespec
#include <immintrin.h>   // Necesario para instrucciones AVX (__m256)
#include <CImg.h>

using namespace cimg_library;

// Data type for image components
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

data_t limitar(data_t valor) {
	if (valor < 0) {
		valor = 0;
	} else if (valor > 255) {
		valor = 255;
	}
	return valor;
}

void filter(filter_args_t args) {
    uint numPixels = args.pixelCount;
    uint i = 0; // Corregido: antes decía "uint 1;"

    // Creamos los vectores para almacenar la suma de cada componente de color
    __m256 vR = _mm256_setzero_ps();
    __m256 vG = _mm256_setzero_ps();
    __m256 vB = _mm256_setzero_ps();

    // Recorremos la imagen de 8 en 8 píxeles usando 'i'
    for (i = 0; i + 8 <= numPixels; i += 8) {
        vR = _mm256_add_ps(vR, _mm256_loadu_ps(args.pRsrc + i));
        vG = _mm256_add_ps(vG, _mm256_loadu_ps(args.pGsrc + i));
        vB = _mm256_add_ps(vB, _mm256_loadu_ps(args.pBsrc + i));
    }

    double sumR = 0;
    double sumG = 0;
    double sumB = 0;
    
    // Juntar las 8 posiciones del vector
    for (int k = 0; k < 8; k++) {   
        sumR += vR[k];
        sumG += vG[k];
        sumB += vB[k];
    }

    // Se suman los píxeles sobrantes continuando desde el valor actual de 'i'
    for (; i < numPixels; i++) {            
        sumR += args.pRsrc[i];
        sumG += args.pGsrc[i];
        sumB += args.pBsrc[i];
    }

    // STEP 2: medias y factores evitando la división por cero
    data_t mediaR = sumR / numPixels;
    data_t mediaG = sumG / numPixels;
    data_t mediaB = sumB / numPixels;
    data_t factorR = 1.0f;
    data_t factorB = 1.0f;

    if (mediaR > 0) {
        factorR = mediaG / mediaR;
    } 
    if (mediaB > 0) {
        factorB = mediaG / mediaB;
    } 

    // Segundo recorrido: Pintar la imagen aplicando los factores
    __m256 vFactorR = _mm256_set1_ps(factorR);
    __m256 vFactorB = _mm256_set1_ps(factorB);
    __m256 vMax = _mm256_set1_ps(255.0f);
    __m256 vMin = _mm256_setzero_ps();

    for (i = 0; i + 8 <= numPixels; i += 8) {
        // Cargamos los 8 rojos y azules y aplicamos el factor
        __m256 r = _mm256_mul_ps(_mm256_loadu_ps(args.pRsrc + i), vFactorR);
        __m256 b = _mm256_mul_ps(_mm256_loadu_ps(args.pBsrc + i), vFactorB);

        // Limitamos entre 0 y 255
        r = _mm256_max_ps(vMin, _mm256_min_ps(r, vMax));
        b = _mm256_max_ps(vMin, _mm256_min_ps(b, vMax));

        // Guardamos en destino
        _mm256_storeu_ps(args.pRdst + i, r);
        _mm256_storeu_ps(args.pGdst + i, _mm256_loadu_ps(args.pGsrc + i));
        _mm256_storeu_ps(args.pBdst + i, b);
    }

    // Píxeles sobrantes
    for (; i < numPixels; i++) {            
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

	struct timespec tStart, tEnd;
	double dElapsedTimeS;

	// Nota: Comenta srcImage.display() y dstImage.display() si ejecutas por SSH sin -X
	srcImage.display(); 

	uint width = srcImage.width();
	uint height = srcImage.height();	
	uint nComp = srcImage.spectrum();

	// Calculating image size in pixels
	filter_args.pixelCount = width * height;
	
	// Allocate memory space for destination image components
	pDstImage = (data_t *) malloc (filter_args.pixelCount * nComp * sizeof(data_t));
	if (pDstImage == NULL) {
		perror("Allocating destination image");
		exit(-2);
	}

	// Pointers to the component arrays of the source image
	filter_args.pRsrc = srcImage.data();
	filter_args.pGsrc = filter_args.pRsrc + filter_args.pixelCount;
	filter_args.pBsrc = filter_args.pGsrc + filter_args.pixelCount;
	
	// Pointers to the RGB arrays of the destination image
	filter_args.pRdst = pDstImage;
	filter_args.pGdst = filter_args.pRdst + filter_args.pixelCount;
	filter_args.pBdst = filter_args.pGdst + filter_args.pixelCount;

	// Algorithm start - Measure initial time
	clock_gettime(CLOCK_REALTIME, &tStart);

	// Corregido: antes decía "filter_args.100"
	for (uint i = 0; i < 100; i++) {
		filter(filter_args);
	}

	// End of the algorithm - Measure the end time
	clock_gettime(CLOCK_REALTIME, &tEnd);

	dElapsedTimeS = (tEnd.tv_sec - tStart.tv_sec);
	dElapsedTimeS += (tEnd.tv_nsec - tStart.tv_nsec) / 1e+9;
	printf("Tiempo total: %f s\n", dElapsedTimeS);

	// Create a new image object with the calculated pixels
	CImg<data_t> dstImage(pDstImage, width, height, 1, nComp);

	// Store destination image in disk
	dstImage.save(DESTINATION_IMG); 

	// Display destination image
	dstImage.display();
	
	// Free memory
	free(pDstImage);

	return 0;
}
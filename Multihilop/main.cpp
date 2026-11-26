/*
 * Main.cpp
 *
 *  Created on: Fall 2019
 */

#include <stdio.h>
#include <math.h>
#include <pthread.h>
#include <CImg.h>

#define NUM_HILOS 4     // Lukas, aqui hay que poner el numero de hilos que queramos usar, en este caso 4;

using namespace cimg_library;

// Data type for image components
// FIXME: Change this type according to your group assignment
typedef long data_t;


const char* SOURCE_IMG      = "bailarina.bmp";
const char* DESTINATION_IMG = "bailarina2.bmp";

typedef struct {
	data_t *pRsrc; 
	data_t *pGsrc;
	data_t *pBsrc;
	data_t *pRdst;
	data_t *pGdst;
	data_t *pBdst;
	uint pixelCount; 
} filter_args_t;
 
data_t limitar(data_t valor) {
	if (valor < 0) {
		valor = 0;
	} else if (valor > 255) {
		valor = 255;
	}
	return valor;
}
// metemos los datos del hilo en una estructura para poder pasarselos a la funcion del hilo
typedef struct {
    filter_args_t args;
    uint inicio, fin;               // trozo de imagen que le toca
    double sumR, sumG, sumB;        // aqui deja sus sumas
    data_t factorR, factorB;        // factores que debe aplicar
} hilo_t;
// Cada hilo suma su trozo de imagen y deja el resultado en su estructura, que luego se sumara en el hilo principal
void *sumar(void *p) {
    hilo_t *h = (hilo_t *) p;
    double r = 0, g = 0, b = 0;
    for (uint i = h->inicio; i < h->fin; i++) {
        r += h->args.pRsrc[i];
        g += h->args.pGsrc[i];
        b += h->args.pBsrc[i];
    }
    h->sumR = r;
    h->sumG = g;
    h->sumB = b;
}
// cada hilo corrige su trozo de imagen aplicando los factores que le pasan desde el hilo principal
void *corregir(void *p) {
    hilo_t *h = (hilo_t *) p;
    for (uint i = h->inicio; i < h->fin; i++) {
        h->args.pRdst[i] = limitar(h->args.pRsrc[i] * h->factorR);
        h->args.pGdst[i] = h->args.pGsrc[i];
        h->args.pBdst[i] = limitar(h->args.pBsrc[i] * h->factorB);
    }
}

void filter (filter_args_t args) {
    hilo_t datos[NUM_HILOS];
    pthread_t hilos[NUM_HILOS];
    uint n = args.pixelCount;
    uint trozo = n / NUM_HILOS;
 
    // Repartimos la imagen
    for (int t = 0; t < NUM_HILOS; t++) {
        datos[t].args = args;
        datos[t].inicio = t * trozo;
        datos[t].fin = datos[t].inicio + trozo;
    }
    datos[NUM_HILOS - 1].fin = n;       // el ultimo se lleva lo que sobre
 
    for (int t = 0; t < NUM_HILOS; t++) {
        pthread_create(&hilos[t], NULL, sumar, &datos[t]);
    }
    for (int t = 0; t < NUM_HILOS; t++) {
        pthread_join(hilos[t], NULL);       // esperar a que terminen
    }
 
    // 2. El hilo principal junta las sumas y calcula medias y factores
    double sumR = 0, sumG = 0, sumB = 0;
    for (int t = 0; t < NUM_HILOS; t++) {
        sumR += datos[t].sumR;
        sumG += datos[t].sumG;
        sumB += datos[t].sumB;
    }
    data_t mediaR = sumR / n;
    data_t mediaG = sumG / n;
    data_t mediaB = sumB / n;
    data_t factorR = 1.0f;
    data_t factorB = 1.0f;
    if (mediaR > 0) factorR = mediaG / mediaR;
    if (mediaB > 0) factorB = mediaG / mediaB;
 
    // 3. Correccion en paralelo
    for (int t = 0; t < NUM_HILOS; t++) {
        datos[t].factorR = factorR;
        datos[t].factorB = factorB;
    }
    // 3. Correccion en paralelo
    for (int t = 0; t < NUM_HILOS; t++) {
        datos[t].factorR = factorR;
        datos[t].factorB = factorB;
    }
    for (int t = 0; t < NUM_HILOS; t++) {
        pthread_create(&hilos[t], NULL, corregir, &datos[t]);
    }
    for (int t = 0; t < NUM_HILOS; t++) {
        pthread_join(hilos[t], NULL);       // esperar a que terminen
    }
}


int main() {

	CImg<data_t> srcImage(SOURCE_IMG);
	filter_args_t filter_args;
	data_t *pDstImage; 

	srcImage.display(); // Displays the source image
	uint width = srcImage.width();// Getting information from the source image
	uint height = srcImage.height();	
	uint nComp = srcImage.spectrum();

	filter_args.pixelCount = width * height;
	
	// Allocate memory space for destination image components
	pDstImage = (data_t *) malloc (filter_args.pixelCount * nComp * sizeof(data_t));
	if (pDstImage == NULL) {
		perror("Allocating destination image");
		exit(-2);
	}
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
	 *  Algorithm.
	 */
    filter(filter_args);

	/***********************************************
	 * End of the algorithm.
	 *   - Measure the end time
	 *   - Calculate the elapsed time
	 */
	clock_gettime(CLOCK_REALTIME, &tEnd);
 
	dElapsedTimeS = (tEnd.tv_sec - tStart.tv_sec);
    dElapsedTimeS += (tEnd.tv_nsec - tStart.tv_nsec) / 1e+9;
    printf("Tiempo total: %f s\n", dElapsedTimeS);
 
	 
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

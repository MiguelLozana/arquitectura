/*
 * Main.cpp
 *
 *  Creado en: otoño de 2019
 */

#include <stdio.h>
#include <stdlib.h>     
#include <time.h>       
#include <math.h>
#include <pthread.h>
#include <CImg.h>

#define NUM_HILOS 14     // Usamos 14 núcleos, por tanto 14 hilos

using namespace cimg_library;

// Tipo de dato de los componentes de la imagen
typedef long data_t;


const char* SOURCE_IMG      = "bailarina.bmp";
const char* DESTINATION_IMG = "bailarina_multithread.bmp";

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
// Metemos los datos del hilo en una estructura para poder pasarselos a la funcion del hilo
typedef struct {
    filter_args_t args;
    uint inicio, fin;               // Trozo de imagen que le toca
    double sumR, sumG, sumB;        // Aquí deja sus sumas
    double factorR, factorB;       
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
    return NULL;                   
}
// Cada hilo corrige su trozo de imagen aplicando los factores que le pasan desde el hilo principal
void *corregir(void *p) {
    hilo_t *h = (hilo_t *) p;
    for (uint i = h->inicio; i < h->fin; i++) {
        h->args.pRdst[i] = limitar(h->args.pRsrc[i] * h->factorR);
        h->args.pGdst[i] = h->args.pGsrc[i];
        h->args.pBdst[i] = limitar(h->args.pBsrc[i] * h->factorB);
    }
    return NULL;                    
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
    datos[NUM_HILOS - 1].fin = n;       // El último se lleva lo que sobre
 
    for (int t = 0; t < NUM_HILOS; t++) {
        pthread_create(&hilos[t], NULL, sumar, &datos[t]);
    }
    for (int t = 0; t < NUM_HILOS; t++) {
        pthread_join(hilos[t], NULL);       // Esperar a que terminen
    }
 
    // 2. El hilo principal junta las sumas y calcula medias y factores
    double sumR = 0, sumG = 0, sumB = 0;
    for (int t = 0; t < NUM_HILOS; t++) {
        sumR += datos[t].sumR;
        sumG += datos[t].sumG;
        sumB += datos[t].sumB;
    }
    double mediaR = sumR / n;       
    double mediaG = sumG / n;
    double mediaB = sumB / n;
    double factorR = 1.0;
    double factorB = 1.0;
    if (mediaR > 0) factorR = mediaG / mediaR;
    if (mediaB > 0) factorB = mediaG / mediaB;
 
    // 3. Correccion en paralelo
    for (int t = 0; t < NUM_HILOS; t++) {
        datos[t].factorR = factorR;
        datos[t].factorB = factorB;
    }
    for (int t = 0; t < NUM_HILOS; t++) {
        pthread_create(&hilos[t], NULL, corregir, &datos[t]);
    }
    for (int t = 0; t < NUM_HILOS; t++) {
        pthread_join(hilos[t], NULL);       // Esperar a que terminen
    }
}


int main() {

	CImg<data_t> srcImage(SOURCE_IMG);
	filter_args_t filter_args;
	data_t *pDstImage; 
	struct timespec tStart, tEnd;   
	double dElapsedTimeS;

	srcImage.display(); // Muestra la imagen original
	uint width = srcImage.width();// Sacamos los datos de la imagen original
	uint height = srcImage.height();	
	uint nComp = srcImage.spectrum();

	filter_args.pixelCount = width * height;
	
	// Reservamos memoria para los componentes de la imagen destino
	pDstImage = (data_t *) malloc (filter_args.pixelCount * nComp * sizeof(data_t));
	if (pDstImage == NULL) {
		perror("Allocating destination image");
		exit(-2);
	}
	filter_args.pRsrc = srcImage.data(); // pRsrc apunta al array del componente R
	filter_args.pGsrc = filter_args.pRsrc + filter_args.pixelCount; // pGsrc apunta al array del componente G
	filter_args.pBsrc = filter_args.pGsrc + filter_args.pixelCount; // pBsrc apunta al array del componente B
	
	// Punteros a los arrays RGB de la imagen destino
	filter_args.pRdst = pDstImage;
	filter_args.pGdst = filter_args.pRdst + filter_args.pixelCount;
	filter_args.pBdst = filter_args.pGdst + filter_args.pixelCount;

	/***********************************************
	 *  Inicio del algoritmo.
	 *   - Medimos el tiempo inicial
	 */
    clock_gettime(CLOCK_REALTIME, &tStart);

	/************************************************
	 *  Algoritmo.
	 */
    filter(filter_args);

	/***********************************************
	 * Fin del algoritmo.
	 *   - Medimos el tiempo final
	 *   - Calculamos el tiempo transcurrido
	 */
	clock_gettime(CLOCK_REALTIME, &tEnd);
 
	dElapsedTimeS = (tEnd.tv_sec - tStart.tv_sec);
    dElapsedTimeS += (tEnd.tv_nsec - tStart.tv_nsec) / 1e+9;
    printf("Tiempo total: %f s\n", dElapsedTimeS);
 
	 
	// Creamos una imagen nueva con los pixeles calculados
	// Para imagenes en color usamos nComp=3,
	// para imagenes en blanco y negro usamos nComp=1.
	CImg<data_t> dstImage(pDstImage, width, height, 1, nComp);
 
	// Guardamos la imagen destino en disco
	dstImage.save(DESTINATION_IMG); 
 
	// Mostramos la imagen destino
	dstImage.display();
	
	// Liberamos la memoria
	free(pDstImage);

	return 0;
}

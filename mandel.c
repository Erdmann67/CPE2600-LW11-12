/*
 * name: Nick Erdmann
 * date: 11/28/2026
 * mandelmovie.c
 * mmultithreading/process program
 */

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include "jpegrw.h"

#define MAX_THREADS 20

// arguments passed to each thread
typedef struct {
    imgRawImage *img;
    double xmin;
    double xmax;
    double ymin;
    double ymax;
    int max;
    int first_row;
    int end_row;
} thread_args;

// local routines
static int iteration_to_color(int i, int max);
static int iterations_at_point(double x, double y, int max);
static void compute_image(imgRawImage *img, double xmin, double xmax,
                          double ymin, double ymax, int max, int thread_count);
static void *compute_region(void *arg);
static void show_help(void);


int main(int argc, char *argv[])
{
    char c;

    // default configuration values
    const char *outfile = "mandel.jpg";
    double xcenter = 0;
    double ycenter = 0;
    double xscale = 4;
    double yscale = 0;
    int image_width = 1000;
    int image_height = 1000;
    int max = 1000;
    int thread_count = 1;

    // read command line arguments
    while ((c = getopt(argc, argv, "x:y:s:W:H:m:o:t:h")) != -1) {

        switch (c) {

            case 'x':
                xcenter = atof(optarg);
                break;

            case 'y':
                ycenter = atof(optarg);
                break;

            case 's':
                xscale = atof(optarg);
                break;

            case 'W':
                image_width = atoi(optarg);
                break;

            case 'H':
                image_height = atoi(optarg);
                break;

            case 'm':
                max = atoi(optarg);
                break;

            case 'o':
                outfile = optarg;
                break;

            // set thread count
            case 't':
                thread_count = atoi(optarg);

                if (thread_count < 1 || thread_count > MAX_THREADS) {
                    fprintf(stderr, "thread count must be between 1 and %d\n",
                            MAX_THREADS);
                    return 1;
                }

                break;

            case 'h':
                show_help();
                return 0;

            default:
                show_help();
                return 1;
        }
    }

    // validate image settings
    if (image_width <= 0 || image_height <= 0 ||
        max <= 0 || xscale <= 0) {

        fprintf(stderr, "image settings must be positive\n");
        return 1;
    }

    // calculate y scale
    yscale = xscale / image_width * image_height;

    // display image configuration
    printf("mandel: x=%lf y=%lf xscale=%lf yscale=%lf max=%d threads=%d outfile=%s\n",
           xcenter, ycenter, xscale, yscale, max, thread_count, outfile);

    // create raw image
    imgRawImage *img = initRawImage(image_width, image_height);

    if (img == NULL) {
        fprintf(stderr, "could not allocate image\n");
        return 1;
    }

    // fill image with black
    setImageCOLOR(img, 0);

    // calculate mandelbrot image
    compute_image(
        img,
        xcenter - xscale / 2,
        xcenter + xscale / 2,
        ycenter - yscale / 2,
        ycenter + yscale / 2,
        max,
        thread_count
    );

    // save completed image
    storeJpegImageFile(img, outfile);

    // free image memory
    freeRawImage(img);

    return 0;
}


// calculate iterations at one point
static int iterations_at_point(double x, double y, int max)
{
    double x0 = x;
    double y0 = y;
    int iter = 0;

    while ((x * x + y * y <= 4) && iter < max) {

        double xt = x * x - y * y + x0;
        double yt = 2 * x * y + y0;

        x = xt;
        y = yt;

        iter++;
    }

    return iter;
}


// calculate the assigned rows for one thread
static void *compute_region(void *arg)
{
    thread_args *args = (thread_args *)arg;

    int width = args->img->width;
    int height = args->img->height;

    // calculate assigned pixels
    for (int j = args->first_row; j < args->end_row; j++) {

        for (int i = 0; i < width; i++) {

            double x = args->xmin +
                       i * (args->xmax - args->xmin) / width;

            double y = args->ymin +
                       j * (args->ymax - args->ymin) / height;

            int iters = iterations_at_point(x, y, args->max);

            setPixelCOLOR(
                args->img,
                i,
                j,
                iteration_to_color(iters, args->max)
            );
        }
    }

    return NULL;
}


// divide image and start threads
static void compute_image(imgRawImage *img,
                          double xmin,
                          double xmax,
                          double ymin,
                          double ymax,
                          int max,
                          int thread_count)
{
    pthread_t threads[MAX_THREADS];
    thread_args args[MAX_THREADS];
    int created = 0;

    // create requested threads
    for (int t = 0; t < thread_count; t++) {

        args[t].img = img;
        args[t].xmin = xmin;
        args[t].xmax = xmax;
        args[t].ymin = ymin;
        args[t].ymax = ymax;
        args[t].max = max;

        // assign rows to each thread
        args[t].first_row = t * img->height / thread_count;
        args[t].end_row = (t + 1) * img->height / thread_count;

        // start thread
        int rc = pthread_create(
            &threads[t],
            NULL,
            compute_region,
            &args[t]
        );

        if (rc != 0) {
            fprintf(stderr, "pthread_create failed for thread %d: %s\n",
                    t, strerror(rc));
            break;
        }

        created++;
    }

    // wait for threads to finish
    for (int t = 0; t < created; t++) {

        int rc = pthread_join(threads[t], NULL);

        if (rc != 0) {
            fprintf(stderr, "pthread_join failed for thread %d: %s\n",
                    t, strerror(rc));
        }
    }

    // stop if not all threads were created
    if (created != thread_count) {
        fprintf(stderr, "created %d of %d requested threads\n",
                created, thread_count);
        exit(EXIT_FAILURE);
    }
}


// convert iterations to pixel color
static int iteration_to_color(int iters, int max)
{
    return (int)(0xFFFFFF * iters / (double)max);
}


// display help information
static void show_help(void)
{
    printf("Use: mandel [options]\n");

    printf("-m <max>      Maximum iterations per point (default=1000)\n");
    printf("-x <coord>    X coordinate of image center (default=0)\n");
    printf("-y <coord>    Y coordinate of image center (default=0)\n");
    printf("-s <scale>    X-axis scale (default=4)\n");
    printf("-W <pixels>   Image width (default=1000)\n");
    printf("-H <pixels>   Image height (default=1000)\n");
    printf("-o <file>     Output filename (default=mandel.jpg)\n");
    printf("-t <threads>  Number of threads, 1 through 20 (default=1)\n");
    printf("-h            Show help\n");

    printf("\nExamples:\n");
    printf("mandel -x -0.5 -y -0.5 -s 0.2 -t 4\n");
    printf("mandel -x -.38 -y -.665 -s .05 -m 100 -t 8\n");
}
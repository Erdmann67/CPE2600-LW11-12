/*
 * name: Nick Erdmann
 * date: 11/28/2026
 * mandelmovie.c
 * this program creates 50 mandelbrot images using child processes and/or threads
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define FRAME_COUNT 50
#define MAX_THREADS 20

int main(int argc, char *argv[])
{
    int process_limit = 1;
    int thread_count = 1;

    double xcenter = -0.5;
    double ycenter = -0.5;
    double start_scale = 0.2;

    int option;
    int next_frame = 0;
    int active_children = 0;
    int child_error = 0;

    // read command line options
    while ((option = getopt(argc, argv, "p:t:x:y:s:h")) != -1) {

        switch (option) {

            case 'p':
                process_limit = atoi(optarg);
                break;

            case 't':
                thread_count = atoi(optarg);
                break;

            case 'x':
                xcenter = atof(optarg);
                break;

            case 'y':
                ycenter = atof(optarg);
                break;

            case 's':
                start_scale = atof(optarg);
                break;

            case 'h':
                printf("usage: %s -p processes -t threads [-x center] [-y center] [-s scale]\n",
                       argv[0]);
                printf("creates 50 images named mandel1.jpg through mandel50.jpg\n");
                return 0;

            default:
                fprintf(stderr, "use -h for help\n");
                return 1;
        }
    }

    // check process count, thread count, and scale
    if (process_limit < 1 || process_limit > FRAME_COUNT ||
        thread_count < 1 || thread_count > MAX_THREADS ||
        start_scale <= 0) {

        fprintf(stderr, "invalid process count, thread count, or scale\n");
        return 1;
    }

    // start children while frames remain
    while (next_frame < FRAME_COUNT || active_children > 0) {

        while (next_frame < FRAME_COUNT &&
               active_children < process_limit) {

            char frame_name[32];
            char x_arg[32];
            char y_arg[32];
            char scale_arg[32];
            char thread_arg[16];

            double scale;
            pid_t pid;

            // decrease scale for each frame
            scale = start_scale *
                    (1.0 - 0.95 * (double)next_frame / (FRAME_COUNT - 1));

            snprintf(frame_name, sizeof(frame_name), "mandel%d.jpg",
                     next_frame + 1);

            snprintf(x_arg, sizeof(x_arg), "%.10f", xcenter);
            snprintf(y_arg, sizeof(y_arg), "%.10f", ycenter);
            snprintf(scale_arg, sizeof(scale_arg), "%.10f", scale);
            snprintf(thread_arg, sizeof(thread_arg), "%d", thread_count);

            // create child process
            pid = fork();

            if (pid < 0) {
                perror("fork");
                child_error = 1;
                break;
            }

            if (pid == 0) {

                // run mandel to create frame
                execl("./mandel", "mandel",
                      "-x", x_arg,
                      "-y", y_arg,
                      "-s", scale_arg,
                      "-t", thread_arg,
                      "-o", frame_name,
                      (char *)NULL);

                // handle execution failure
                perror("execl");
                _exit(127);
            }

            active_children++;
            next_frame++;
        }

        if (active_children > 0) {

            int status;
            pid_t finished;

            // wait for a child to finish
            do {
                finished = waitpid(-1, &status, 0);
            } while (finished < 0 && errno == EINTR);

            if (finished < 0) {
                perror("waitpid");
                return 1;
            }

            active_children--;

            // check child exit status
            if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
                child_error = 1;
            }

        } else if (child_error) {
            break;
        }
    }

    // report errors
    if (child_error) {
        fprintf(stderr, "one or more frames could not be created\n");
        return 1;
    }

    printf("created %d frames using %d processes and %d threads per process\n",
           FRAME_COUNT, process_limit, thread_count);

    return 0;
}
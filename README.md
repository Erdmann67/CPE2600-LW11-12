# CPE2600-LW11
WHEN READING THIS FILE USE RAW OPTION
**Program instructions**
$ make
$ ./mandelmovie -p (integer of child processes)
$ ffmpeg -i mandel%d.jpg mandel.mp4
$ xdg-open mandel.mp4
**End instructions**

**Program testing**
Note: all test were performed when my laptop was hovering at ~15% CPU usage and ~80% mem, these values never maxed out
process#	Time(s)
1	        532.897
2	        168.077
5	        93.833
10	      57.549
20	      50.639
Graphed data: https://github.com/user-attachments/assets/78e33d1c-2de3-496b-bbeb-f8bca89d348f
The graph gives the equation t=381.09x^-0.762 with and R-squared value of 0.9131
This equation isn't very accurate, observable in the lower R-squared value, but still gives a good representation to the change in time depending on the amount of child processes. This equation breaks very soon as once you try to use more than half the amount of values that need to be made, the program slows down. For example 50 processes takes more than a minute.

**LAB 12**
Introducing threads can speed up the image processing alot.
$ ./mandelmovie -p (integer of child processes) -t (integer of threads)

Testing was at similar conditions as previously:

# Processes	1 Thread	2 Threads	4 Threads	8 Threads	16 Threads
1	          567	      223	      95	      76	      63
2	          164	      110	      74    	  62	      62
5	          104	      64	      64	      57	      67
10	         93	      60	      55	      53	      79
20	        69	      69	      55	      54	      58

It appears that the average best process to threads is around 10 processes and 8 threads.

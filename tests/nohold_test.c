/* "nohold" regression test: another device must not drop the client that is streaming.
 * Linux build, after cmake has built the airplay target in $B:
 *   L=$(find $B -name '*.a'); gcc -Ilib tests/nohold_test.c -o nohold_test $L $L \
 *     $(pkg-config --libs libplist-2.0 openssl) -ldns_sd -lpthread -lm && ./nohold_test
 * A and B are 127.0.0.2 and 127.0.0.3. Exit code = number of failed checks. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <stdint.h>
#include <stdbool.h>
#include "raop.h"
static int resets, flushes, open_c;
static void ap(void*c,raop_ntp_t*n,audio_decode_struct*d){} static void vp(void*c,raop_ntp_t*n,video_decode_struct*d){}
static void vr(void*c,reset_type_t t){resets++;} static void vf(void*c){flushes++;} static void ci(void*c){open_c++;} static void cd(void*c){open_c--;}
static void fb(void*c){} static void cr(void*c,int r){}
static unsigned short port;
static int conn(const char*src){int s=socket(AF_INET,SOCK_STREAM,0);struct sockaddr_in a={.sin_family=AF_INET};inet_pton(AF_INET,src,&a.sin_addr);bind(s,(void*)&a,sizeof a);
 struct sockaddr_in d={.sin_family=AF_INET,.sin_port=htons(port)};inet_pton(AF_INET,"127.0.0.1",&d.sin_addr);if(connect(s,(void*)&d,sizeof d))perror("connect");struct timeval tv={3,0};setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv);return s;}
static int req(int s){const char*q="POST /feedback RTSP/1.0\r\nCSeq: 1\r\n\r\n";char b[512];if(send(s,q,strlen(q),MSG_NOSIGNAL)<0)return -1;int n=recv(s,b,511,0);if(n<=0)return -1;b[n]=0;return atoi(b+9);}
static void lg(void*c,int l,const char*m){if(getenv("V"))fprintf(stderr,"  %s\n",m);}
static int fails;
static void ok(const char*n,int got,int want){printf("%s %s (got %d want %d)\n",got==want?"PASS":"FAIL",n,got,want);fails+=got!=want;}
int main(){raop_callbacks_t c={0};c.audio_process=ap;c.video_process=vp;c.video_reset=vr;c.video_flush=vf;c.conn_init=ci;c.conn_destroy=cd;c.conn_feedback=fb;c.conn_reset=cr;
 raop_t*r=raop_init(&c);raop_set_log_callback(r,lg,NULL);if(raop_init2(r,1,"02:00:00:00:00:01","")){puts("init2 failed");return 2;}
 port=0;raop_start_httpd(r,&port);
 int a=conn("127.0.0.2");ok("A connects",req(a),200);
 int b=conn("127.0.0.3");ok("B refused while A active",req(b),409);
 usleep(1300000);
 ok("A still works",req(a),200);ok("A picture not reset",resets,0);ok("A picture not flushed",flushes,0);ok("refused connection closed",open_c,1);
 for(int i=0;i<20;i++){int x=conn("127.0.0.3");req(x);close(x);} usleep(1300000);ok("A works after 20 mis-presses",req(a),200);ok("no leaked slot",open_c,1);
 int a2=conn("127.0.0.2");ok("A reconnects at once",req(a2),200);usleep(1300000);ok("A new session works",req(a2),200);ok("old A session dropped",open_c,1);
 int b2=conn("127.0.0.3");ok("B refused again",req(b2),409);
 sleep(11);int b3=conn("127.0.0.3");ok("B accepted once A is silent 11s",req(b3),200);
 printf("fails=%d\n",fails);return fails;}

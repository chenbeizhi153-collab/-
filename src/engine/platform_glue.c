/* Reused verbatim from ~/workspace/3ds-game/source/glue.c. */
/* glue.c -- minimal libsysbase replacement for the generic newlib.
 *
 * ROOT-CAUSE FIX (loading hang at splash ~30%):
 * libctru devoptab drivers obtain their per-device state from
 * r->deviceData, NOT from the devoptab itself:
 *   romfs_open:   fileobj->mount = (romfs_mount*)r->deviceData;
 *                 then navigateToDir() dereferences mount->cwd.
 *   archive_open: archive_fsdevice *device = r->deviceData;
 * The old glue memset the _reent to zero and never set deviceData,
 * so the first romfs:/ fopen (town.bin, right after splash 30)
 * dereferenced a NULL mount -> data abort -> emulator stuck on the
 * splash screen. sdmc:/ only appeared to work because archive_dev
 * falls back to the cwd device (sdmc, first mounted) when
 * deviceData is NULL and the path has no "dev:" prefix -- which the
 * old glue also stripped. Stripping the prefix is wrong in general:
 * the libctru drivers parse "dev:" themselves (archive_fixpath,
 * romfs navigateToDir), and a stripped archive path silently
 * resolves against the cwd device instead of the named one.
 * Fix: set r.deviceData = dt->deviceData in every dispatcher and
 * pass the full, unstripped path, matching real libsysbase.
 */
#include <sys/iosupport.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#define MAX_DEVICES 35 /* STD_MAX in sys/iosupport.h */
#define MAX_HANDLES 64
const devoptab_t *devoptab_list[MAX_DEVICES];
static __handle handles[MAX_HANDLES];
static unsigned char handle_inuse[MAX_HANDLES];
extern char *fake_heap_start; extern char *fake_heap_end;
char *fake_heap_start; char *fake_heap_end;
static int errno_val;
int *__errno(void){ return &errno_val; }
int FindDevice(const char *name){
  if(!name) return -1;
  const char *colon=strchr(name,':');
  if(!colon) return -1;
  size_t len=colon-name;
  for(int i=0;i<MAX_DEVICES;i++){ if(devoptab_list[i]&&devoptab_list[i]->name&&strlen(devoptab_list[i]->name)==len&&strncmp(devoptab_list[i]->name,name,len)==0) return i; }
  return -1;
}
/* Build the _reent the drivers expect: deviceData is mandatory. */
static void mk_reent(struct _reent*r,const devoptab_t*dt){
  memset(r,0,sizeof(*r));
  r->deviceData=dt?dt->deviceData:NULL;
}
static const devoptab_t* handle_dt(int fd){
  if(fd<3||fd>=MAX_HANDLES||!handle_inuse[fd]) return NULL;
  int dev=(int)handles[fd].device;
  if(dev<0||dev>=MAX_DEVICES) return NULL;
  return devoptab_list[dev];
}
int _open(const char*path,int flags,int mode){
  int dev=FindDevice(path); if(dev<0){errno_val=ENOENT;return -1;}
  const devoptab_t*dt=devoptab_list[dev];
  if(!dt||!dt->open_r){errno_val=ENOSYS;return -1;}
  for(int i=3;i<MAX_HANDLES;i++) if(!handle_inuse[i]){
    void*fs=calloc(1,dt->structSize?dt->structSize:64);
    if(!fs){errno_val=ENOMEM;return -1;}
    struct _reent r; mk_reent(&r,dt);
    /* Full path: drivers strip/validate "dev:" themselves. */
    if(dt->open_r(&r,fs,path,flags,mode)!=0){free(fs);errno_val=r._errno?r._errno:ENOENT;return -1;}
    handles[i].device=(unsigned int)dev; handles[i].fileStruct=fs; handles[i].refcount=1;
    handle_inuse[i]=1; return i;
  }
  errno_val=EMFILE; return -1;
}
int _close(int fd){
  const devoptab_t*dt=handle_dt(fd); if(!dt)return -1;
  struct _reent r; mk_reent(&r,dt);
  int rc=dt->close_r?dt->close_r(&r,handles[fd].fileStruct):0;
  if(rc!=0&&r._errno)errno_val=r._errno;
  free(handles[fd].fileStruct); handles[fd].fileStruct=0; handles[fd].refcount=0;
  handle_inuse[fd]=0; return rc;
}
int _read(int fd,char*buf,int len){
  const devoptab_t*dt=handle_dt(fd); if(!dt||!dt->read_r){errno_val=EBADF;return -1;}
  if(len<0){errno_val=EINVAL;return -1;}
  struct _reent r; mk_reent(&r,dt);
  int rc=(int)dt->read_r(&r,handles[fd].fileStruct,buf,(size_t)len);
  if(rc<0&&r._errno)errno_val=r._errno;
  return rc;
}
int _write(int fd,const char*buf,int len){
  if(fd>=0&&fd<3) return len; /* stdout/stderr: sink, never block */
  const devoptab_t*dt=handle_dt(fd); if(!dt||!dt->write_r){errno_val=EBADF;return -1;}
  if(len<0){errno_val=EINVAL;return -1;}
  struct _reent r; mk_reent(&r,dt);
  int rc=(int)dt->write_r(&r,handles[fd].fileStruct,buf,(size_t)len);
  if(rc<0&&r._errno)errno_val=r._errno;
  return rc;
}
off_t _lseek(int fd,off_t pos,int dir){
  const devoptab_t*dt=handle_dt(fd); if(!dt||!dt->seek_r){errno_val=EBADF;return (off_t)-1;}
  struct _reent r; mk_reent(&r,dt);
  off_t rc=dt->seek_r(&r,handles[fd].fileStruct,pos,dir);
  if(rc==(off_t)-1&&r._errno)errno_val=r._errno;
  return rc;
}
int _fstat(int fd,struct stat*st){
  if(!st){errno_val=EINVAL;return -1;}
  memset(st,0,sizeof(*st));
  const devoptab_t*dt=handle_dt(fd);
  if(!dt){ /* stdio fds: report a character device, size 0 */
    if(fd>=0&&fd<3){st->st_mode=S_IFCHR;st->st_blksize=512;return 0;}
    errno_val=EBADF;return -1;
  }
  if(!dt->fstat_r){errno_val=ENOSYS;return -1;} /* never fake st_size=0 success */
  struct _reent r; mk_reent(&r,dt);
  int rc=dt->fstat_r(&r,handles[fd].fileStruct,st);
  if(rc!=0){if(r._errno)errno_val=r._errno;return rc;}
  if(!st->st_mode)st->st_mode=S_IFREG;
  if(st->st_blksize<=0)st->st_blksize=512; /* newlib sizes its FILE buffer from this */
  return 0;
}
int _stat(const char*path,struct stat*st){
  int dev=FindDevice(path); if(dev<0){errno_val=ENOENT;return -1;}
  const devoptab_t*dt=devoptab_list[dev];
  if(!dt||!dt->stat_r){errno_val=ENOSYS;return -1;}
  struct _reent r; mk_reent(&r,dt);
  int rc=dt->stat_r(&r,path,st);
  if(rc!=0&&r._errno)errno_val=r._errno;
  else if(rc==0&&st&&st->st_blksize<=0)st->st_blksize=512;
  return rc;
}
int _isatty(int fd){(void)fd;return 0;}
int _unlink(const char*path){
  int dev=FindDevice(path); if(dev<0){errno_val=ENOENT;return -1;}
  const devoptab_t*dt=devoptab_list[dev];
  if(!dt||!dt->unlink_r){errno_val=ENOSYS;return -1;}
  struct _reent r; mk_reent(&r,dt);
  int rc=dt->unlink_r(&r,path);
  if(rc!=0&&r._errno)errno_val=r._errno;
  return rc;
}
int chdir(const char*path){
  int dev=FindDevice(path);
  if(dev<0) return 0; /* no device prefix: keep cwd, never block/fail startup */
  const devoptab_t*dt=devoptab_list[dev];
  if(!dt||!dt->chdir_r) return 0;
  struct _reent r; mk_reent(&r,dt);
  int rc=dt->chdir_r(&r,path);
  if(rc!=0&&r._errno)errno_val=r._errno;
  return rc;
}
int _gettimeofday(struct timeval*tv,void*tz){(void)tz; if(tv){tv->tv_sec=0;tv->tv_usec=0;} return 0;}
/* Heap: libctru allocateHeaps auto-splits remaining commit memory
 * (app heap capped at 24MiB), far above this game's ~1.1MiB of
 * assets + 0.35MiB BSS framebuffers, so heap size was never the
 * hang. Guard the bounds anyway: no handing out memory before
 * __libctru_init sets fake_heap_*, no overflow past fake_heap_end,
 * negative increments (malloc trim) cannot go below the base. */
void *_sbrk(int incr){
  static char*heap=0; static char*base=0;
  if(!fake_heap_start||!fake_heap_end||fake_heap_end<=fake_heap_start){errno_val=ENOMEM;return (void*)-1;}
  if(!heap){heap=base=fake_heap_start;}
  if(incr>=0){
    if((long long)(fake_heap_end-heap)<(long long)incr){errno_val=ENOMEM;return (void*)-1;}
  }else{
    if((long long)(heap-base)<-(long long)incr){errno_val=ENOMEM;return (void*)-1;}
  }
  char*prev=heap; heap+=incr; return prev;
}
void _exit(int rc){ extern void __libctru_exit(int); __libctru_exit(rc); while(1){} }
int _kill(int pid,int sig){(void)pid;(void)sig;return -1;}
int _getpid(void){return 1;}
int _link(const char*a,const char*b){(void)a;(void)b;return -1;}
int mkdir(const char*path,mode_t mode){
  int dev=FindDevice(path); if(dev<0){errno_val=ENOENT;return -1;}
  const devoptab_t*dt=devoptab_list[dev];
  if(!dt||!dt->mkdir_r){errno_val=ENOSYS;return -1;}
  struct _reent r; mk_reent(&r,dt);
  int rc=dt->mkdir_r(&r,path,mode);
  if(rc!=0&&r._errno)errno_val=r._errno;
  return rc;
}
int rename(const char*a,const char*b){
  int dev=FindDevice(a); if(dev<0){errno_val=ENOENT;return -1;}
  const devoptab_t*dt=devoptab_list[dev];
  if(!dt||!dt->rename_r){errno_val=ENOSYS;return -1;}
  struct _reent r; mk_reent(&r,dt);
  int rc=dt->rename_r(&r,a,b);
  if(rc!=0&&r._errno)errno_val=r._errno;
  return rc;
}
void * __service_ptr;
int AddDevice(const devoptab_t*dt){ for(int i=0;i<MAX_DEVICES;i++) if(!devoptab_list[i]){devoptab_list[i]=dt;return i;} return -1; }
int RemoveDevice(const char*name){ int i=FindDevice(name); if(i>=0)devoptab_list[i]=0; return i; }
const devoptab_t* GetDeviceOpTab(const char*name){ int i=FindDevice(name); return i>=0?devoptab_list[i]:0; }
void setDefaultDevice(int dev){(void)dev;}
void _init(void){}
/* __alloc_handle users (soc/gdb) own the fileStruct slot; track
 * occupancy separately so _open never reuses a live handle and
 * _close never free()s a sentinel pointer. */
int __alloc_handle(int device){
  for(int i=3;i<MAX_HANDLES;i++) if(!handle_inuse[i]){
    handles[i].device=(unsigned int)device; handles[i].fileStruct=0; handles[i].refcount=1;
    handle_inuse[i]=1; return i;
  }
  return -1;
}
__handle* __get_handle(int fd){ return (fd>=0&&fd<MAX_HANDLES)?&handles[fd]:0; }
void __release_handle(int fd){
  if(fd>=3&&fd<MAX_HANDLES){handles[fd].fileStruct=0;handles[fd].refcount=0;handle_inuse[fd]=0;}
}
unsigned int __apt_appid=0x300; /* APPID_APPLICATION for CIA launch */ unsigned int __system_runflags; void* __system_arglist;
int dup2(int a,int b){(void)a;return b;}

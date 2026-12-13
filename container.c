#define _GNU_SOURCE
#include<errno.h>
#include<fcntl.h>
#include<sched.h>
#include<signal.h>
#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<sys/mount.h>
#include<sys/stat.h>
#include<sys/types.h>
#include<sys/wait.h>
#include<unistd.h>
#define STACK_SZ (1024*1024)

struct cfg{
    char *host;
    char *rootfs;
    char *mem_max;
    char **argv;
};

void set_cgroup(pid_t pid,const char *mem){
    char dir[256],path[512],buf[64];
    snprintf(dir,sizeof(dir),"/sys/fs/cgroup/nbox_%d",pid);
    if(mkdir(dir,0755)<0&&errno!=EEXIST){
        perror("cgroup mkdir");
        return;
    }
    if(mem){
        snprintf(path,sizeof(path),"%s/memory.max",dir);
        int fd=open(path,O_WRONLY);
        if(fd>=0){
            if(write(fd,mem,strlen(mem))<0)perror("write memory.max");
            close(fd);
        }
    }
    snprintf(path,sizeof(path),"%s/cgroup.procs",dir);
    int fd=open(path,O_WRONLY);
    if(fd>=0){
        int n=snprintf(buf,sizeof(buf),"%d",pid);
        if(write(fd,buf,n)<0)perror("write cgroup.procs");
        close(fd);
    }
}

void clean_cgroup(pid_t pid){
    char dir[256];
    snprintf(dir,sizeof(dir),"/sys/fs/cgroup/nbox_%d",pid);
    rmdir(dir);
}

int child_fn(void *arg){
    struct cfg *c=(struct cfg*)arg;

    if(sethostname(c->host,strlen(c->host))<0){
        perror("sethostname");
        return 1;
    }

    if(mount(NULL,"/",NULL,MS_REC|MS_PRIVATE,NULL)<0){
        perror("mount private");
        return 1;
    }

    if(chroot(c->rootfs)<0){
        perror("chroot");
        return 1;
    }
    if(chdir("/")<0){
        perror("chdir");
        return 1;
    }

    mkdir("/proc",0555);
    if(mount("proc","/proc","proc",0,NULL)<0){
        perror("mount proc");
        return 1;
    }
    execvp(c->argv[0],c->argv);
    perror("execvp");
    return 127;
}

int main(int argc,char **argv){
    if(argc<4){
        fprintf(stderr,"Usage: sudo %s <rootfs> <mem_limit_bytes> <cmd> [args...]\n",argv[0]);
        return 1;
    }
    struct cfg c;
    c.rootfs=argv[1];
    c.mem_max=strcmp(argv[2],"0")?argv[2]:NULL;
    c.host="nbox-container";
    c.argv=&argv[3];
    char *stack=malloc(STACK_SZ);
    if(!stack){
        perror("malloc");
        return 1;
    }
    int flags=CLONE_NEWPID|CLONE_NEWUTS|CLONE_NEWNS|SIGCHLD;
    pid_t pid=clone(child_fn,stack+STACK_SZ,flags,&c);
    if(pid<0){
        perror("clone");
        free(stack);
        return 1;
    }
    set_cgroup(pid,c.mem_max);
    int st=0;
    waitpid(pid,&st,0);
    clean_cgroup(pid);
    free(stack);
    return WIFEXITED(st)?WEXITSTATUS(st):1;
}
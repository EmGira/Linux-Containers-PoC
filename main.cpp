#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/mount.h>
#include <unistd.h>
#include <sys/stat.h>

const char* JAIL_PATH = "./jail";

int create_bash(void);
int child(void *args);
const char* create_jail(void); 
int add_bin_executable(char *exec_name, const char* jail_path); 
char* extract_lib_path(char *line); 
int copy_lib_in_jail(char *lib_path, const char* jail_path); 
void cleanup_jail(const char* jail_path);

int main(){
    int namespaces = CLONE_NEWUTS|CLONE_NEWPID|CLONE_NEWIPC|CLONE_NEWNS|CLONE_NEWNET; 

    const char *jail_path = create_jail();
    
    char bash[1024] = "bash";
    char ls[1024] = "ls";
    add_bin_executable(bash, jail_path);
    add_bin_executable(ls, jail_path);

    long p = clone(child, (char *)malloc(4096) + 4096, SIGCHLD|namespaces, NULL);
   
    if( p == -1){
        perror("clone");
        cleanup_jail(JAIL_PATH);
        return 1;
    }

    printf("child PID: %ld\n", p);
    waitpid(p, NULL, 0);

    cleanup_jail(JAIL_PATH);
    return 0;
}

int child(void *args){
    (void)args;
    pid_t pid = getpid();
    printf("Container PID: %d\n", pid);
    create_bash();
    return 0;
}

int create_bash(void){
    const char *hostname = "BipContainer";
    if(sethostname(hostname, sizeof(char) * strlen(hostname)) != 0){
        perror("sethostname"); 
        return 1;
    }
    
    if (chdir(JAIL_PATH) != 0) {
        perror("chdir");
        return 1;
    }

    if (chroot(".") != 0) {
        perror("chroot");
        return 1;
    }
    
    mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL);

    if (mount("proc", "/proc", "proc", 0, NULL) != 0) {
        perror("mount proc");
    }

    char *const newargv[] = { (char*)"/bin/bash", NULL };
    execv("/bin/bash", newargv);
    perror("exec");
    exit(EXIT_FAILURE);
}

int add_bin_executable(char *exec_name, const char *jail_path){
    printf("adding executable: %s... \n", exec_name);
    char command[2048];
    char src_path[1024];

    // Try /bin first, then /usr/bin
    snprintf(src_path, sizeof(src_path), "/bin/%s", exec_name);
    if (access(src_path, F_OK) != 0) {
        snprintf(src_path, sizeof(src_path), "/usr/bin/%s", exec_name);
    }

    snprintf(command, sizeof(command), "cp -u %s %s/bin", src_path, jail_path);
    system(command); 

    snprintf(command, sizeof(command), "ldd %s", src_path);
    FILE *fs = popen(command, "r"); 
    
    int buffersize = 1024;
    char *line = (char*) malloc(buffersize);
    char *lib_path;
    
    fgets(line, buffersize, fs); // skip linux-vdso
    while(fgets(line, buffersize, fs)){
        lib_path = extract_lib_path(line);
        if(lib_path != NULL)
            copy_lib_in_jail(lib_path, jail_path);
    }
   
    pclose(fs);
    free(line);
    return 0;
}

char* extract_lib_path(char *line) {
    char *token = strtok(line, " \t\n"); 
    while (token != NULL) {
        if (token[0] == '/') {
            return token; 
        }
        token = strtok(NULL, " \t\n"); 
    }
    return NULL;
}

int copy_lib_in_jail(char *lib_path, const char* jail_path){
    char command[1024];
    snprintf(command, sizeof(command), "cp --parents -u %s %s", lib_path, jail_path);
    system(command);
    return 0;
}

const char* create_jail(void){
    printf("Creating jail environment at %s...\n", JAIL_PATH);
    
    mkdir(JAIL_PATH, 0755);
    
    char subdirs[][16] = {"bin", "lib", "lib64", "proc", "usr"};
    for(int i = 0; i < 5; i++) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", JAIL_PATH, subdirs[i]);
        mkdir(path, 0755);
    }

    return JAIL_PATH;
}

void cleanup_jail(const char* jail_path) {
    printf("\nCleaning up jail environment...\n");
    char command[1024];
    // We need to unmount proc if it was mounted, but since it's in a new namespace 
    // and we might be outside, the simplest way is to just rm -rf.
    // However, if the mount is still active, rm -rf might fail or be messy.
    // In this specific PoC, rm -rf usually handles it if the child is dead.
    snprintf(command, sizeof(command), "rm -rf %s", jail_path);
    system(command);
}

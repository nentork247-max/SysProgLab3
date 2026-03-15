#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX_PROCESSES 5
#define MAX_VPAGES 50
#define FRAMES 20

#define QUANTUM 20
#define TOTAL_REFERENCES 5000
#define WS_CHANGE 200
#define R_RESET 50

typedef struct {
    int present;
    int referenced;
    int modified;
    int frame;
    int in_swap;
} Page;

typedef struct {
    int number;
    int process;
    int page;
} Frame;

typedef struct {
    int pid;
    int num_pages;
    int ws_size;
    int working_set[MAX_VPAGES];
    Page pages[MAX_VPAGES];
} Process;

Frame frames[FRAMES];
Process processes[MAX_PROCESSES];

int process_count = 3;
int free_frames = FRAMES;

int page_faults = 0;
int references = 0;

int algorithm = 0; // 0 Random, 1 NRU

int random_int(int max) {
    return rand() % max;
}

void init_frames() {
    for(int i=0;i<FRAMES;i++) {
        frames[i].number = i;
        frames[i].process = -1;
        frames[i].page = -1;
    }
}

void init_processes() {

    for(int p=0;p<process_count;p++) {

        processes[p].pid = p;
        processes[p].num_pages = 10 + random_int(20);
        processes[p].ws_size = 5;

        for(int i=0;i<processes[p].num_pages;i++) {
            processes[p].pages[i].present = 0;
            processes[p].pages[i].referenced = 0;
            processes[p].pages[i].modified = 0;
            processes[p].pages[i].frame = -1;
            processes[p].pages[i].in_swap = 0;
        }

        for(int i=0;i<processes[p].ws_size;i++)
            processes[p].working_set[i] = random_int(processes[p].num_pages);
    }
}

int choose_page(Process *p) {

    double r = (double)rand()/RAND_MAX;

    if(r < 0.9)
        return p->working_set[random_int(p->ws_size)];
    else
        return random_int(p->num_pages);
}

void change_working_set(Process *p) {

    for(int i=0;i<p->ws_size;i++)
        p->working_set[i] = random_int(p->num_pages);
}

int random_replace() {
    return random_int(FRAMES);
}

int nru_replace() {

    int class0[FRAMES], class1[FRAMES], class2[FRAMES], class3[FRAMES];
    int c0=0,c1=0,c2=0,c3=0;

    for(int i=0;i<FRAMES;i++) {

        int pid = frames[i].process;
        int page = frames[i].page;

        Page *pg = &processes[pid].pages[page];

        int r = pg->referenced;
        int m = pg->modified;

        int cl = 2*r + m;

        if(cl==0) class0[c0++] = i;
        else if(cl==1) class1[c1++] = i;
        else if(cl==2) class2[c2++] = i;
        else class3[c3++] = i;
    }

    if(c0) return class0[random_int(c0)];
    if(c1) return class1[random_int(c1)];
    if(c2) return class2[random_int(c2)];
    return class3[random_int(c3)];
}

int find_free_frame() {

    for(int i=0;i<FRAMES;i++)
        if(frames[i].process==-1)
            return i;

    return -1;
}

void reset_reference_bits() {

    for(int p=0;p<process_count;p++)
        for(int i=0;i<processes[p].num_pages;i++)
            processes[p].pages[i].referenced = 0;
}

void replace_page(int frame_index, int pid, int page) {

    Frame *f = &frames[frame_index];

    if(f->process != -1) {

        Page *old =
            &processes[f->process].pages[f->page];

        if(old->modified)
            old->in_swap = 1;

        old->present = 0;
        old->frame = -1;
    }

    f->process = pid;
    f->page = page;

    Page *pg = &processes[pid].pages[page];

    pg->present = 1;
    pg->frame = frame_index;
}

void access_page(Process *p) {

    int page = choose_page(p);
    int write = (rand()%100) < 30;

    references++;

    printf("P%d -> page %d (%s)\n",
           p->pid,page,write?"write":"read");

    Page *pg = &p->pages[page];

    if(!pg->present) {

        printf("PAGE FAULT\n");
        page_faults++;

        int frame = find_free_frame();

        if(frame==-1) {

            if(algorithm==0)
                frame = random_replace();
            else
                frame = nru_replace();
        }

        replace_page(frame,p->pid,page);
    }

    pg->referenced = 1;

    if(write)
        pg->modified = 1;
}

void simulation() {

    int ref_counter = 0;

    while(references < TOTAL_REFERENCES) {

        for(int p=0;p<process_count;p++) {

            for(int q=0;q<QUANTUM;q++) {

                access_page(&processes[p]);

                ref_counter++;

                if(ref_counter % WS_CHANGE == 0)
                    change_working_set(&processes[p]);

                if(ref_counter % R_RESET == 0)
                    reset_reference_bits();

                if(references >= TOTAL_REFERENCES)
                    return;
            }
        }
    }
}

int main() {

    srand(time(NULL));

    printf("Choose algorithm\n");
    printf("0 - Random\n1 - NRU\n");
    scanf("%d",&algorithm);

    init_frames();
    init_processes();

    simulation();

    printf("\n==== RESULT ====\n");
    printf("References: %d\n",references);
    printf("Page faults: %d\n",page_faults);
    printf("Fault rate: %.2f%%\n",
           100.0*page_faults/references);

    return 0;
}
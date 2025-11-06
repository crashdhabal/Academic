#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

typedef struct gainBin 
{
    int index;
    int maxPart;
    int lock;
    struct gainBin *next, *prev;
} gainBin;

typedef struct lockedBin 
{
    int index;
    int c_error;
    int prevPart;
    int changedPart;
    struct lockedBin *next, *prev;
} lockedBin;

typedef struct Edge 
{
    int destination_vertex_id;
    int conn_energy;
    struct Edge* next;
} Edge;

typedef struct Vertex 
{
    int partition;
    gainBin* ptr;
    Edge* head;      
} Vertex;

typedef struct Graph 
{
    int num_vertices;
    Vertex* vertices; 
} Graph;

Edge* create_edge(int dest, int weight) 
{
    Edge* new_edge = (Edge*)malloc(sizeof(Edge));
    if (new_edge == NULL) 
    {
        perror("Memory allocation failed for new_edge");
        exit(EXIT_FAILURE);
    }
    new_edge->destination_vertex_id = dest;
    new_edge->conn_energy = weight;
    new_edge->next = NULL;
    return new_edge;
}

// Function to create a graph with a given number of vertices
Graph* create_graph(int num_v,int num_p) 
{
    Graph* graph = (Graph*)malloc(sizeof(Graph));
    if (graph == NULL) 
    {
        perror("Memory allocation failed for graph");
        exit(EXIT_FAILURE);
    }
    graph->num_vertices = num_v;
    graph->vertices = (Vertex*)malloc(num_v * sizeof(Vertex));
    if (graph->vertices == NULL) 
    {
        perror("Memory allocation failed for graph->vertices");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < num_v; i++) 
    {
        graph->vertices[i].head = NULL;
        graph->vertices[i].partition = i%num_p;
    }
    return graph;
}

// Function to add an undirected, weighted edge
void add_edge(Graph* graph, int src, int dest, int weight) 
{
    // Add edge from src to dest
    Edge* new_edge = create_edge(dest, weight);
    new_edge->next = graph->vertices[src].head;
    graph->vertices[src].head = new_edge;

    // Add edge from dest to src (since it's undirected)
    new_edge = create_edge(src, weight);
    new_edge->next = graph->vertices[dest].head;
    graph->vertices[dest].head = new_edge;
}

void define_tAndE(Graph* graph, int src, int p)
{
    graph->vertices[src].partition=p;
}

// Function to print the graph
void print_graph(Graph* graph) 
{
    printf("Graph Adjacency List:\n");
    for (int i = 0; i < graph->num_vertices; i++) 
    {
        printf("Vertex %d (partition = %d): ", i, graph->vertices[i].partition);
        Edge* current = graph->vertices[i].head;
        while (current != NULL) 
        {
            printf("-> %d (weight: %d) ", current->destination_vertex_id, current->conn_energy);
            current = current->next;
        }
        printf("\n");
    }
}

int calculate_energy_time(Graph* graph,int num_vertices,int num_processors,int E[num_vertices][num_processors],int T[num_vertices][num_processors],int choice)
{
    int energy_node=0,energy_comm=0,time_node=0;
    for (int i = 0; i < graph->num_vertices; i++) 
    {
        int temp_p = graph->vertices[i].partition;
        energy_node += E[i][temp_p];
        time_node += T[i][temp_p];
        Edge* current = graph->vertices[i].head;
        while (current != NULL) 
        {
            if(graph->vertices[current->destination_vertex_id].partition!=temp_p)
                energy_comm += current->conn_energy;
            current = current->next;
        }
    }
    return choice==0?(energy_node+energy_comm/2):time_node;
}
// Function to free graph memory
void free_graph(Graph* graph) 
{
    for (int i = 0; i < graph->num_vertices; i++) 
    {
        Edge* current = graph->vertices[i].head;
        while (current != NULL) 
        {
            Edge* temp = current;
            current = current->next;
            free(temp);
        }
    }
    free(graph->vertices);
    free(graph);
}


float temperature(int k,int kmax)
{
    return 1.0-k/(double)kmax;
}

float Prob(int e, int enew,float T)
{
    if(enew<e)
        return 1;
    return (float)exp(((-(enew-e))/T));
}

void sa(Graph* graph,int num_vertices,int num_processors,int E[num_vertices][num_processors],int T[num_vertices][num_processors])
{
    //• s ← s0; e ← E(s) // Initial state, energy.
    //• sbest ← s; ebest ← e // Initial "best" solution
    int ini_state [num_vertices];int e = 0;
    int best_state [num_vertices];int e_best = 0;
    //int new_state [num_vertices];
    for(int i=0;i<num_vertices;i++)
    {
        //graph->vertices[i].partition = i%num_p;
        ini_state[i] = i%num_processors;
        best_state[i] = ini_state[i];
        //new_state[i] = graph->vertices[i].partition;
    }

    e = calculate_energy_time(graph,num_vertices,num_processors,E,T,0);
    e_best = e;


    int k = 0; int kmax =50;int emax = 1;      //• k ← 0 // Energy evaluation count.

    printf("Before Simulated Annealing:\nbest energy %d\n",e_best);
    for(int i = 0;i<num_vertices;i++)
    {
        printf("Task %d partition %d\n",i,best_state[i]);
    }

    while(k<kmax && e>emax)                     //• while k < kmax and e > emax // While time left & not good enough:
    {
        float T = temperature(k,kmax);          //• T ← temperature(k/kmax) // Temperature calculation.
        int task_to_move = rand()%num_vertices; //• snew ← neighbour(s) // Pick some neighbour.

        int curr_part = ini_state[task_to_move];
        int part_to_move_to = rand()%num_processors;
        while(1)
        {
            if(part_to_move_to != curr_part)
                break;
            part_to_move_to = rand()%num_processors;
        }

        int curr_gain=E[task_to_move][curr_part]-E[task_to_move][part_to_move_to];
        Edge* neighs = graph->vertices[task_to_move].head;
        while (neighs != NULL) 
        {
            if(ini_state[neighs->destination_vertex_id]==curr_part)
                curr_gain-=neighs->conn_energy;
            else if(ini_state[neighs->destination_vertex_id]==part_to_move_to)
                curr_gain+=neighs->conn_energy;
            neighs = neighs -> next;
        }

        int enew = e - curr_gain;               //• enew ← E(snew) // Compute its energy.
        if(Prob(e,enew,T)>rand()%100/100.0)     //• if P(e, enew, T) > random() then// Should we move to it?
        {
            ini_state[task_to_move]=part_to_move_to;
            e = enew;                           //• s ← snew; e ← enew// Yes, change state.
        }                                        

        if(enew < e_best)                        //• if enew < ebest then// Is this a new best?
        {
            for(int i=0;i<num_vertices;i++)
                best_state[i] = ini_state[i];
            e_best = enew;
        }                                       //• sbest ← snew; ebest ← enew// Save 'new neighbour' to 'best found'.
        k++;                                    //• k ← k + 1 // One more evaluation done
    }

    printf("After Simulated Annealing:\nbest energy %d\n",e_best);
    for(int i = 0;i<num_vertices;i++)
    {
        printf("Task %d partition %d\n",i,best_state[i]);
    }
    
}

int main() 
{
    int num_vertices = 0;
    int num_processors = 0;
    int num_edges = 0;
    int D=0;
    scanf("%d", &num_vertices);
    scanf("%d", &num_processors);
    scanf("%d", &D);
    Graph* graph = create_graph(num_vertices,num_processors);
    scanf("%d",&num_edges);

    int Energy[num_vertices][num_processors];
    int Time[num_vertices][num_processors];

    for(int i = 0;i<num_edges;i++)
    {
        int input_src,input_dest,input_wt = 0;
        scanf("%d %d %d",&input_src,&input_dest,&input_wt);
        add_edge(graph,input_src,input_dest,input_wt);
    }

    for(int i = 0;i<num_vertices;i++)
    {
        printf("Enter \n");
        for(int j = 0;j<num_processors;j++)
        {
            scanf("%d",&Time[i][j]);
        }
    }

    for(int i = 0;i<num_vertices;i++)
    {
        printf("Enter \n");
        for(int j = 0;j<num_processors;j++)
        {
            scanf("%d",&Energy[i][j]);
        }
    }

    
    
    //print_graph(graph);
    struct timespec start_time, end_time;
    long elapsed_ns;

    clock_gettime(CLOCK_MONOTONIC, &start_time);
    
    sa(graph,num_vertices,num_processors,Energy,Time);
    
    clock_gettime(CLOCK_MONOTONIC, &end_time);

    // Calculate the elapsed time in nanoseconds
    elapsed_ns = (end_time.tv_sec - start_time.tv_sec) * 1000000000L +
                 (end_time.tv_nsec - start_time.tv_nsec);

    printf("Execution time: %ld nanoseconds\n", elapsed_ns);
    
    //print_graph(graph);
    
    free_graph(graph);
    return 0;
}



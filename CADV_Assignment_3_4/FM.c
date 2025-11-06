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

void print_gain_buckets(int num_processors,int maxGain,gainBin* GainBins[num_processors][maxGain*2+1])
{
    for(int i = 0;i < num_processors; i++)
    {
        printf("Processor %d\n",i);
        for(int j = 0; j < maxGain*2+1 ; j++)
        {
            gainBin* temp = GainBins[i][j];
            if(temp->next == NULL)
                continue;
            temp = temp -> next;
            while(temp != NULL)
            {
                printf("task %d, gain %d , move to %d\n",temp -> index,j-maxGain,temp->maxPart);
                temp = temp -> next;
            }
        }
    }
}

int find_compatible(Graph* graph,int num_vertices,int num_processors,int E[num_vertices][num_processors],int T[num_vertices][num_processors],int maxGain,gainBin* GainBins[num_processors][maxGain*2+1], int last_energy,int D,int* tG)
{
    int times[num_processors];
    for(int i = 0; i < num_processors; i++)
        times[i] = 0;
    for(int i = 0; i < num_vertices; i++)
    {
        times[graph -> vertices[i].partition] += T[i][graph -> vertices[i].partition];
    }
    int task_to_move=-1;
    int task_gain = -1;
    for(int i = 0;i < num_processors; i++)
    {
        for(int j = maxGain*2; j >= 0 ; j--)
        {
            gainBin* temp = GainBins[i][j];
            if(temp->next == NULL)
                continue;
            temp = temp -> next;
            while(temp != NULL)
            {
                //printf("task %d, gain %d , move to %d\n",temp -> index,j-maxGain,temp->maxPart);
                if(abs((times[i]-T[temp -> index][i])-(times[temp->maxPart]+T[temp -> index][temp->maxPart]))<=D)
                {
                    if(j>task_gain)
                    {
                        task_gain = j;
                        task_to_move = temp -> index;
                    }
                }
                temp = temp -> next;
            }
        }
    }
    *tG = task_gain-maxGain;
    return task_to_move;
}

int fm_pass(Graph* graph,int num_vertices,int num_processors,int E[num_vertices][num_processors],int T[num_vertices][num_processors],int maxGain,gainBin* GainBins[num_processors][maxGain*2+1], int last_energy,int D)
{
    //init buckets

    int temp_indices_count = maxGain*2+1;
    for (int i = 0; i < num_processors; i++) 
    {
        for (int j = 0; j < temp_indices_count; j++) 
        {
            gainBin* node = GainBins[i][j]->next;
            while (node) 
            {
                gainBin* tmp = node;
                node = node->next;
                free(tmp);
            }
            GainBins[i][j]->next = NULL;
        }
    }

    lockedBin* locked = (lockedBin*)malloc(sizeof(lockedBin));
    locked -> index = -1;
    locked -> c_error = -1;
    locked -> prevPart = -1;
    locked -> changedPart = -1;
    locked -> next = NULL;
    locked -> prev = NULL;

    for (int i = 0; i < num_vertices; i++) 
    {
        //printf("Vertex %d (partition = %d): ", i, graph->vertices[i].partition);
        int taskMaxGain = -9999;
        int curr_part = graph->vertices[i].partition;
        int taskMaxPart = curr_part;
        for(int j = 0; j < num_processors; j++)
        {
            if(j==curr_part)
                continue;
            int curr_gain=E[i][curr_part]-E[i][j];
            Edge* current = graph->vertices[i].head;
            while (current != NULL) 
            {
                if(graph->vertices[current->destination_vertex_id].partition==curr_part)
                    curr_gain-=current->conn_energy;
                else if(graph->vertices[current->destination_vertex_id].partition==j)
                    curr_gain+=current->conn_energy;
                //printf("-> %d (weight: %d) ", current->destination_vertex_id, current->conn_energy);
                current = current->next;
            }

            if(curr_gain>taskMaxGain)
            {
                taskMaxGain = curr_gain;
                taskMaxPart = j;
            }
        }
        gainBin* temp = (gainBin*)malloc(sizeof(gainBin));
        temp -> next = GainBins[curr_part][taskMaxGain+maxGain]->next;
        temp -> prev = GainBins[curr_part][taskMaxGain+maxGain];
        if(GainBins[curr_part][taskMaxGain+maxGain]->next != NULL)
            GainBins[curr_part][taskMaxGain+maxGain]->next->prev = temp;
        GainBins[curr_part][taskMaxGain+maxGain]->next = temp;
        temp -> index = i;
        temp -> maxPart = taskMaxPart;
        graph -> vertices[i].ptr = temp;
        //printf("\n");
    }
    //print_gain_buckets(num_processors,maxGain,GainBins);
    //init buckets done

    //select a vertex
    int task = 0;
    int task_gain = 0;
    int breaker = 0;
    //int loop =0;
    while(1)
    {
        scanf("%d",&breaker);
        task = find_compatible(graph,num_vertices,num_processors,E,T,maxGain,GainBins,last_energy,D,&task_gain);
        if(task==-1)
            break;
        printf("Selected task = %d\n",task);
        //remove task from bucket
        gainBin* toBeRemoved = graph -> vertices[task].ptr;
        int tempPrevPart = graph -> vertices[task].partition;
        printf("task %d, move to %d\n",toBeRemoved -> index,toBeRemoved->maxPart);
        if (toBeRemoved->prev) toBeRemoved->prev->next = toBeRemoved->next;
        if (toBeRemoved->next) toBeRemoved->next->prev = toBeRemoved->prev;
        toBeRemoved -> lock =1;
        printf("___________D____________\n");
        print_gain_buckets(num_processors,maxGain,GainBins);
        printf("___________D____________\n");
        //move to the other partition
        
        graph -> vertices[task].partition = toBeRemoved -> maxPart;
        int tempChangedPart = graph -> vertices[task].partition;;
        //for each neighbour, update their gains
        Edge* neighs = graph->vertices[task].head;
        while (neighs != NULL) 
        {
            
            int i = neighs -> destination_vertex_id;
            if(graph->vertices[i].ptr -> lock == 1)
            {
                neighs = neighs -> next;
                continue;
            }
            int taskMaxGain = -9999;
            int curr_part = graph->vertices[i].partition;
            int taskMaxPart = curr_part;
            for(int j = 0; j < num_processors; j++)
            {
                if(j==curr_part)
                    continue;
                
                int curr_gain=E[i][curr_part]-E[i][j];
                Edge* current = graph->vertices[i].head;
                while (current != NULL) 
                {
                    
                    if(graph->vertices[current->destination_vertex_id].partition==curr_part)
                        curr_gain-=current->conn_energy;
                    else if(graph->vertices[current->destination_vertex_id].partition==j)
                        curr_gain+=current->conn_energy;
                    //printf("-> %d (weight: %d) ", current->destination_vertex_id, current->conn_energy);
                    current = current->next;
                }

                if(curr_gain>taskMaxGain)
                {
                    taskMaxGain = curr_gain;
                    taskMaxPart = j;
                }
            }
            //printf("hey there\n");
            gainBin* tempRemoval = graph -> vertices[i].ptr;
            if(tempRemoval -> prev) tempRemoval -> prev -> next = tempRemoval -> next;
            if(tempRemoval -> next) tempRemoval -> next -> prev = tempRemoval -> prev;
            
            gainBin* temp = (gainBin*)malloc(sizeof(gainBin));
            temp -> next = GainBins[curr_part][taskMaxGain+maxGain]->next;
            temp -> prev = GainBins[curr_part][taskMaxGain+maxGain];
            if(GainBins[curr_part][taskMaxGain+maxGain]->next != NULL)
                GainBins[curr_part][taskMaxGain+maxGain]->next->prev = temp;
            GainBins[curr_part][taskMaxGain+maxGain]->next = temp;
            temp -> index = i;
            temp -> maxPart = taskMaxPart;
            graph -> vertices[i].ptr = temp;

            neighs = neighs -> next;
        }
        printf("___________A____________\n");
        print_gain_buckets(num_processors,maxGain,GainBins);
        printf("___________A____________\n");
        //add gain to a cumulative array
        lockedBin* temp_lock = (lockedBin*)malloc(sizeof(lockedBin));
        temp_lock -> next = locked->next;
        temp_lock -> prev = locked;
        if(locked->next != NULL)
            locked->next->prev = temp_lock;
        locked->next = temp_lock;
        temp_lock -> index = task;
        temp_lock -> c_error = (temp_lock->next!=NULL)?temp_lock->next->c_error+task_gain:task_gain;
        temp_lock -> prevPart = tempPrevPart;
        temp_lock -> changedPart = tempChangedPart;
        
    }
    
    //roll back to best gain
    lockedBin* temp_lock = locked->next;
    int max=-9999;int count = 0;int maxstep = 0;
    while(temp_lock!=NULL)
    {
        printf("changed task %d from %d to %d , with cumulative gain %d\n",temp_lock -> index,temp_lock -> prevPart,temp_lock -> changedPart, temp_lock -> c_error);
        if(temp_lock -> c_error > max)
        {
            max = temp_lock -> c_error;
            maxstep = count;
        }
        temp_lock = temp_lock -> next;
        count++;
    }
    printf("rollback %d steps , get max %d gain\n",maxstep,max);
    temp_lock = locked->next;
    for(int i=0;i<maxstep;i++)
    {
        graph -> vertices[temp_lock -> index].partition = temp_lock -> prevPart;
        temp_lock = temp_lock -> next;
    }
    printf("___________________PASS COMPLETE_________________________\n");
    //return best gain



    return max;
}

void fm(Graph* graph,int num_vertices,int num_processors,int E[num_vertices][num_processors],int T[num_vertices][num_processors],int maxGain,gainBin* GainBins[num_processors][maxGain*2+1],int D)
{
    //int current_energy = calculate_energy_time(graph,num_vertices,num_processors,E,T,0);
    //printf("%d",current_energy);
    int parts[num_vertices];
    int last_parts[num_vertices];
    for(int i=0;i<num_vertices;i++)
        parts[i] = graph -> vertices[i].partition;
    int last_energy=0, last_gain=0;
    int current_gain = -9999999;
    while(1)
    {
        printf("hey");
        last_gain = current_gain;
        for(int i=0;i<num_vertices;i++)
            last_parts[i] = parts[i];
        current_gain = fm_pass(graph,num_vertices,num_processors,E,T,maxGain,GainBins,last_energy,D);
        for(int i=0;i<num_vertices;i++)
            parts[i] = graph -> vertices[i].partition;
        if(current_gain<last_gain)
        {
            current_gain = last_gain;
            for(int i=0;i<num_vertices;i++)
                graph -> vertices[i].partition = last_parts[i];
            break;
        }
    }
    printf("Max gain = %d\n", current_gain);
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

    int maxGain = 200;
    gainBin* GainBins[num_processors][maxGain*2+1];
    int temp_indices_count = maxGain*2+1;

    
    for(int i = 0 ;i<num_processors;i++)
    {
        for(int j = 0 ; j<temp_indices_count; j++)
        {
            gainBin* temp = (gainBin*)malloc(sizeof(gainBin));
            temp -> index = -1;
            temp -> maxPart = -1;
            temp -> next = NULL;
            temp -> prev = NULL;
            temp -> lock = 0;
            GainBins[i][j] = temp;
        }
    }
    
    int iniE = calculate_energy_time(graph,num_vertices,num_processors,Energy,Time,0);
    printf("Initial time: %d \n",calculate_energy_time(graph,num_vertices,num_processors,Energy,Time,1));
    
    
    printf("DONE\n");
    //randomizePartition(graph);
    //int power_table[num_vertices][num_processors] = {{},{},{}};
    //int time_table[num_vertices][num_processors] = {{},{},{}}
    
    
    //print_graph(graph);
    struct timespec start_time, end_time;
    long elapsed_ns;
    clock_gettime(CLOCK_MONOTONIC, &start_time);
    
    fm(graph,num_vertices,num_processors,Energy,Time,maxGain,GainBins,D);
    
    
    clock_gettime(CLOCK_MONOTONIC, &end_time);
    
    elapsed_ns = (end_time.tv_sec - start_time.tv_sec) * 1000000000L +
    (end_time.tv_nsec - start_time.tv_nsec);
    
    print_graph(graph);
    printf("Initial energy before FM: %d \n",iniE);
    printf("Final energy after FM: %d \n",calculate_energy_time(graph,num_vertices,num_processors,Energy,Time,0));
    printf("Execution time: %ld nanoseconds\n", elapsed_ns);
    
    //print_graph(graph);
    
    free_graph(graph);
    return 0;
}



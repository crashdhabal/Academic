#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

typedef struct Edge 
{
    int destination_vertex_id;
    struct Edge* next;
} Edge;

typedef struct Vertex 
{
    int ptype;
    float rank;
    float sched_time;
    int preds;
    int temp_preds;
    Edge* head;      
} Vertex;

typedef struct Graph 
{
    int num_vertices;
    Vertex* vertices; 
} Graph;

Edge* create_edge(int dest) 
{
    Edge* new_edge = (Edge*)malloc(sizeof(Edge));
    if (new_edge == NULL) 
    {
        perror("Memory allocation failed for new_edge");
        exit(EXIT_FAILURE);
    }
    new_edge->destination_vertex_id = dest;
    new_edge->next = NULL;
    return new_edge;
}

// Function to create a graph with a given number of vertices
Graph* create_graph(int num_v,int P[num_v]) 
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
        graph->vertices[i].ptype = P[i];
        graph->vertices[i].rank = -1;
        graph->vertices[i].preds = 0;
        graph->vertices[i].temp_preds = 0;
        graph->vertices[i].sched_time = -1;
    }
    return graph;
}

void add_edge(Graph* graph, int src, int dest) 
{
    // Add edge from src to dest
    Edge* new_edge = create_edge(dest);
    new_edge->next = graph->vertices[src].head;
    graph->vertices[src].head = new_edge;
    graph->vertices[dest].preds++;
    graph->vertices[dest].temp_preds++;
}
// Function to print the graph
void print_graph(Graph* graph) 
{
    printf("Graph Adjacency List:\n");
    for (int i = 0; i < graph->num_vertices; i++) 
    {
        printf("Vertex %d (ptype = %d): (schedtime=  %f) preds: %d", i, graph->vertices[i].ptype,graph->vertices[i].sched_time,graph->vertices[i].preds);
        Edge* current = graph->vertices[i].head;
        while (current != NULL) 
        {
            printf("-> %d ", current->destination_vertex_id);
            current = current->next;
        }
        printf("\n");
    }
}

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

float ranker(Graph* graph, int node,int num_v,int ptype,int T[num_v][ptype])
{
    if(graph->vertices[node].rank!=-1)
        return graph->vertices[node].rank;
    Edge* current = graph->vertices[node].head;
    float max_rank = 0;
    while (current != NULL) 
    {
        //printf("-> %d ", current->destination_vertex_id);
        float temp = ranker(graph,current->destination_vertex_id,num_v,ptype,T);
        if(temp>max_rank)
            max_rank = temp;
        current = current->next;
    }
    graph -> vertices[node].rank = T[node][graph->vertices[node].ptype]+max_rank;
    return T[node][graph->vertices[node].ptype]+max_rank;
}

void update_task_states(Graph* graph,int num_v,int node,int ptype,int T[num_v][ptype],int taskstate[num_v],int time,int proc_count[ptype])
{
    //printf("node %d",graph->vertices[node].temp_preds);
    if(graph ->vertices[node].preds <= 0 && taskstate[node] == 0)
    {
        taskstate[node] = 1;
        //return;
    }
    if(graph ->vertices[node].preds!=0)
        graph ->vertices[node].preds--;
    if((graph -> vertices[node].sched_time+T[node][graph->vertices[node].ptype])<time && taskstate[node] == 2)
    {
        taskstate[node] = 3;
        proc_count[graph -> vertices[node].ptype] ++;
        return;
    }
    Edge* current = graph->vertices[node].head;
    while (current != NULL && taskstate[node]==3) 
    {
        //printf("hi1\n");
        //printf("-> %d ", current->destination_vertex_id);
        update_task_states(graph,num_v,current->destination_vertex_id,ptype,T,taskstate,time,proc_count);
        current = current->next;
    }
    return;
}

void schedule(Graph* graph, int node,int num_v,int ptype,int T[num_v][ptype],int proc_count[ptype])
{
    graph->vertices[0].preds=0;
    graph->vertices[0].temp_preds=0;
    //printf("node %d",graph->vertices[node].temp_preds);
    int sched_count = num_v;
    int task_state[num_v];
    for(int i= 0;i<num_v;i++) //0 cant be scheduled now,1 can be scheduled,2 ongoing,3 finished
        task_state[i] = 0;
    int time=0;

    //update_task_states(graph,num_v,node,ptype,T,task_state,time,proc_count);
    while(sched_count>0)
    {
        update_task_states(graph,num_v,node,ptype,T,task_state,time,proc_count);
        /* for(int temp_p=0;temp_p<num_v;temp_p++)
        {
            printf("%d %d\n",temp_p,task_state[temp_p]);
        } */
        //return;
        //printf("hi1");
        for(int i=0;i<ptype;i++)
        {
            
            //printf("allocation loop\n");
            for(int k=0;k<proc_count[i];k++)
            {
                int curr_rank = -1;
                int max_rank = -1;
                int task_with_max_rank = -1;
                //get list of compatible tasks of length smaller than processor count
                for(int j=0;j<num_v;j++)
                {
                    //choose tasks to schedule based on rank
                    if(task_state[j]==1&&graph->vertices[j].ptype==i)
                        curr_rank = graph->vertices[j].rank;
                    if(curr_rank>max_rank&&task_state[j]==1&&graph->vertices[j].ptype==i)
                    {
                        max_rank = curr_rank;
                        task_with_max_rank = j;
                    }
                    
                }
                if(task_with_max_rank != -1)
                {
                    graph->vertices[task_with_max_rank].sched_time = time;
                    sched_count--;
                    printf("schedule %d %d\n",time,task_with_max_rank);
                    //reduce proc_count here
                    task_state[task_with_max_rank]=2;
                    proc_count[graph->vertices[task_with_max_rank].ptype]--;
                    for(int l = 0;l<ptype;l++)
                        printf("%d %d\n",l,proc_count[l]);
                }
            }
        }
        time++;
    }
}

int main() 
{
    int num_vertices = 0;
    int num_processors_types = 0;
    int num_edges = 0;

    scanf("%d", &num_vertices);
    scanf("%d", &num_processors_types);

    int processor_count[num_processors_types];
    int processor_task[num_vertices];

    for(int i =0; i < num_processors_types;i++)
    {
        scanf("%d",&processor_count[i]);
    }

    for(int i =0; i < num_vertices;i++)
    {
        scanf("%d",&processor_task[i]);
    }

    Graph* graph = create_graph(num_vertices,processor_task);
    scanf("%d",&num_edges);

    int Time[num_vertices][num_processors_types];

    for(int i = 0;i<num_edges;i++)
    {
        int input_src,input_dest = 0;
        scanf("%d %d",&input_src,&input_dest);
        add_edge(graph,input_src,input_dest);
    }

    for(int i = 0;i<num_vertices;i++)
    {
        for(int j = 0;j<num_processors_types;j++)
        {
            scanf("%d",&Time[i][j]);
        }
    }    

    float crit_time = ranker(graph,0,num_vertices,num_processors_types,Time);
    print_graph(graph);
    printf("%f\n",crit_time);
    schedule(graph,0,num_vertices,num_processors_types,Time,processor_count);
    print_graph(graph);
}



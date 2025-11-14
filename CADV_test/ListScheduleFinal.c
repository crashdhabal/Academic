#include <stdio.h>
#include <stdlib.h>

typedef struct Edge {
    int destination_vertex_id;
    struct Edge* next;
} Edge;

typedef struct Vertex {
    int ptype;
    float rank;
    float sched_time;
    int preds;
    int temp_preds;
    Edge* head;      
} Vertex;

typedef struct Graph {
    int num_vertices;
    Vertex* vertices; 
} Graph;

Edge* create_edge(int dest) {
    Edge* new_edge = (Edge*)malloc(sizeof(Edge));
    new_edge->destination_vertex_id = dest;
    new_edge->next = NULL;
    return new_edge;
}

Graph* create_graph(int num_v, int P[num_v]) {
    Graph* graph = (Graph*)malloc(sizeof(Graph));
    graph->num_vertices = num_v;
    graph->vertices = (Vertex*)malloc(num_v * sizeof(Vertex));
    for (int i = 0; i < num_v; i++) {
        graph->vertices[i].head = NULL;
        graph->vertices[i].ptype = P[i];
        graph->vertices[i].rank = -1;
        graph->vertices[i].preds = 0;
        graph->vertices[i].temp_preds = 0;
        graph->vertices[i].sched_time = -1;
    }
    return graph;
}

void add_edge(Graph* graph, int src, int dest) {
    Edge* new_edge = create_edge(dest);
    new_edge->next = graph->vertices[src].head;
    graph->vertices[src].head = new_edge;
    graph->vertices[dest].preds++;
    graph->vertices[dest].temp_preds++;
}

float ranker(Graph* graph, int node, int num_v, int ptype, int T[num_v][ptype]) {
    if (graph->vertices[node].rank != -1)
        return graph->vertices[node].rank;

    Edge* current = graph->vertices[node].head;
    float max_rank = 0;
    while (current != NULL) {
        float temp = ranker(graph, current->destination_vertex_id, num_v, ptype, T);
        if (temp > max_rank)
            max_rank = temp;
        current = current->next;
    }
    graph->vertices[node].rank = T[node][graph->vertices[node].ptype] + max_rank;
    return graph->vertices[node].rank;
}

void update_task_states(Graph* graph, int num_v, int node, int ptype, int T[num_v][ptype],
                        int taskstate[num_v], int time, int proc_count[ptype]) {

    if (graph->vertices[node].temp_preds <= 0 && taskstate[node] == 0)
        taskstate[node] = 1;

    if ((graph->vertices[node].sched_time + T[node][graph->vertices[node].ptype]) < time &&
        taskstate[node] == 2) {
        taskstate[node] = 3;
        proc_count[graph->vertices[node].ptype]++;

        Edge* e = graph->vertices[node].head;
        while (e != NULL) {
            graph->vertices[e->destination_vertex_id].temp_preds--;
            e = e->next;
        }
    }
}

void schedule(Graph* graph, int num_v, int ptype, int T[num_v][ptype], int proc_count[ptype]) {
    int sched_count = num_v;
    int task_state[num_v];
    for (int i = 0; i < num_v; i++)
        task_state[i] = 0;

    int time = 0;
    while (sched_count > 0) {
        for (int n = 0; n < num_v; n++)
            update_task_states(graph, num_v, n, ptype, T, task_state, time, proc_count);

        for (int i = 0; i < ptype; i++) {
            for (int k = 0; k < proc_count[i]; k++) {
                float max_rank = -1;
                int task_with_max_rank = -1;

                for (int j = 0; j < num_v; j++) {
                    if (task_state[j] == 1 && graph->vertices[j].ptype == i &&
                        graph->vertices[j].rank > max_rank) {
                        max_rank = graph->vertices[j].rank;
                        task_with_max_rank = j;
                    }
                }

                if (task_with_max_rank != -1) {
                    graph->vertices[task_with_max_rank].sched_time = time;
                    task_state[task_with_max_rank] = 2;
                    proc_count[graph->vertices[task_with_max_rank].ptype]--;
                    sched_count--;
                    printf("Time %d: Scheduled task %d on processor type %d\n", 
                           time, task_with_max_rank, i);
                }
            }
        }
        time++;
    }
}

void print_graph(Graph* graph) {
    printf("Graph:\n");
    for (int i = 0; i < graph->num_vertices; i++) {
        printf("Vertex %d (ptype=%d, rank=%.2f, sched=%.2f, preds=%d): ", 
               i, graph->vertices[i].ptype, graph->vertices[i].rank,
               graph->vertices[i].sched_time, graph->vertices[i].preds);
        Edge* e = graph->vertices[i].head;
        while (e != NULL) {
            printf("-> %d ", e->destination_vertex_id);
            e = e->next;
        }
        printf("\n");
    }
}

int main() {
    int num_vertices, num_processor_types, num_edges;
    scanf("%d %d", &num_vertices, &num_processor_types);

    int processor_count[num_processor_types];
    int processor_task[num_vertices];

    for (int i = 0; i < num_processor_types; i++)
        scanf("%d", &processor_count[i]);

    for (int i = 0; i < num_vertices; i++)
        scanf("%d", &processor_task[i]);

    scanf("%d", &num_edges);

    Graph* graph = create_graph(num_vertices, processor_task);
    int Time[num_vertices][num_processor_types];

    for (int i = 0; i < num_edges; i++) {
        int src, dest;
        scanf("%d %d", &src, &dest);
        add_edge(graph, src, dest);
    }

    for (int i = 0; i < num_vertices; i++)
        for (int j = 0; j < num_processor_types; j++)
            scanf("%d", &Time[i][j]);

    for (int i = 0; i < num_vertices; i++)
        if (graph->vertices[i].rank == -1)
            ranker(graph, i, num_vertices, num_processor_types, Time);

    print_graph(graph);
    schedule(graph, num_vertices, num_processor_types, Time, processor_count);
    print_graph(graph);
}

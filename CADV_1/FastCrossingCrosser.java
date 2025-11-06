import java.util.Scanner;
import java.util.PriorityQueue;
import java.util.HashMap;
import java.util.Map;
public class FastCrossingCrosser
{
    //static int car_speed=5;
    public static void main(String args[])
    {
        //Input sequence
        //Take number of crossings
        //Create crossings with R and G values
        //Create neighbours of each of these Crossings with a crossing time

        Scanner sc = new Scanner(System.in);
        System.out.println("Enter the number of crossings");
        int num_crossing = sc.nextInt();
        Crossing temp_c[] = new Crossing[num_crossing];
        System.out.println("Enter node details, label, red duration, green duration");
        int temp_in_count = 0;
        for(int a1 = 0 ; a1< num_crossing; a1++)
        {
            System.out.println("Crossing"+temp_in_count++);
            char temp_char = (char)sc.next().charAt(0);
            int temp_red = sc.nextInt();
            int temp_green = sc.nextInt();
            temp_c[a1] = new Crossing(temp_char,temp_red,temp_green);
            System.out.println(temp_c[a1]);
        }
        Crossings temp_place = new Crossings();

        temp_place.map = temp_c;
        temp_place.setGoal(temp_c[temp_in_count-1]);

        System.out.println("Now enter the details of the connecting roads"+temp_in_count++);
        temp_in_count = 0;
        for(int a1 = 0 ; a1< num_crossing; a1++)
        {
            System.out.println("Crossing" + temp_in_count++);
            System.out.println("Number of neighbours");
            int temp_j = sc.nextInt();
            System.out.println("Enter neighbours as neighbour index, crossing time");
            Road temp_r[] = new Road[temp_j];
            for(int b1 = 0; b1 < temp_j ; b1 ++)
            {
                temp_r[b1] = new Road(temp_place.map[sc.nextInt()],sc.nextInt());
            }
            temp_place.map[a1].addNeighboursArr(temp_r);
        }

        System.out.println(temp_place.crosserDijkstra(temp_place.map[0]));
        System.out.println(temp_place.crosserGreedy(temp_place.map[0]));
        
        //Test Case 1 
        Crossing A = new Crossing('A',3,7);
        Crossing B = new Crossing('B',3,5);
        Crossing C = new Crossing('C',3,3);
        Crossing D = new Crossing('D',3,3);

        Crossings place1 = new Crossings(A,B,C,D);
        place1.setGoal(D);
        
        A.addNeighbours(new Road(B,5),new Road(D,3));
        B.addNeighbours(new Road(C,2));
        D.addNeighbours(new Road(C,2));
        
        //System.out.println(traverse(A));
        
        System.out.println(place1.crosserDijkstra(A));
        System.out.println(place1.crosserGreedy(A));
        /* PriorityQueue<Crossing> queue1 = new PriorityQueue<>();
        for(Crossing a:place1.map)
            queue1.add(a);
        System.out.println(queue1.toString()); */
        System.out.println("____________________________________");
        //end Test Case 1

        //Test Case 2
        Crossing A2 = new Crossing('A',0,5);
        Crossing B2 = new Crossing('B',3,3);
        Crossing C2 = new Crossing('C',0,5);

        Crossings place2 = new Crossings(A2,B2,C2);
        place2.setGoal(C2);

        A2.addNeighbours(new Road(B2, 4), new Road(C2, 10));
        B2.addNeighbours(new Road(C2, 3));

        System.out.println(place2.crosserDijkstra(A2));
        System.out.println(place2.crosserGreedy(A2));
        /* PriorityQueue<Crossing> queue2 = new PriorityQueue<>();
        for(Crossing a:place2.map)
            queue2.add(a);
        System.out.println(queue2.toString()); */
        System.out.println("____________________________________");
        //end Test Case 2

        //Test Case 3
        Crossing A3 = new Crossing('A',2,3);
        Crossing B3 = new Crossing('B',2,2);
        Crossing C3 = new Crossing('C',3,3);
        Crossing D3 = new Crossing('D',0,5);

        Crossings place3 = new Crossings(A3,B3,C3,D3);
        place3.setGoal(D3);
        
        A3.addNeighbours(new Road(B3,2),new Road(D3,12));
        B3.addNeighbours(new Road(C3,4));
        C3.addNeighbours(new Road(D3,3));
        
        System.out.println(place3.crosserDijkstra(A3));
        System.out.println(place3.crosserGreedy(A3));

        /* PriorityQueue<Crossing> queue3 = new PriorityQueue<>();
        for(Crossing a:place3.map)
            queue3.add(a);
        System.out.println(queue3.toString()); */
        System.out.println("____________________________________");
        //end Test Case 3

        //Test Case 4
        Crossing A4 = new Crossing('A',3,3);
        Crossing B4 = new Crossing('B',6,2);
        Crossing C4 = new Crossing('C',6,4);
        Crossing D4 = new Crossing('D',3,3);
        Crossing E4 = new Crossing('E',0,5);

        Crossings place4 = new Crossings(A4,B4,C4,D4,E4);
        place4.setGoal(E4);
        
        A4.addNeighbours(new Road(B4,3),new Road(D4,2));
        B4.addNeighbours(new Road(C4,3), new Road(D4,2));
        C4.addNeighbours(new Road(E4,4));
        D4.addNeighbours(new Road(E4,9));
        
        System.out.println(place4.crosserDijkstra(A4));
        System.out.println(place4.crosserGreedy(A4));

        /* PriorityQueue<Crossing> queue4 = new PriorityQueue<>();
        for(Crossing a:place4.map)
            queue4.add(a);
        System.out.println(queue4.toString()); */
        //end Test Case 4

    }

    static float traverse(Crossing curr)
    {
        int time = 0;
        if(curr.visited)
            return 0;
        else
        {
            System.out.println(curr.name);
            curr.visited = true;
            if(curr.neighbours!=null)
            {
                for(Road a:curr.neighbours)
                {
                    time+=a.crossTime+traverse(a.crossing);
                }
            }
        }
        return time;
    } 

}

class Crossings
{
    Crossing [] map;
    Crossing goal;
    Crossings()
    {
        this.map = null;
    }
    Crossings(Crossing... n)
    {
        this.map = n;
    }

    void reset_visited()
    {
        for(Crossing t:this.map)
        {
            t.visited = false;
        }
    }

    void setGoal(Crossing g)
    {
        this.goal = g;
    }

    int crosserDP(Crossing t, int curr_time)
    {
        if(t.name == goal.name)
            return curr_time;
        return 0;
    }

    int crosserDijkstra(Crossing s)
    {
        System.out.println("Dijkstra");
        PriorityQueue<Crossing> queue = new PriorityQueue<>();
        for(Crossing a:map)
            queue.add(a);
        s.dist = 0;
        while(!queue.isEmpty())
        {
            Crossing temp = queue.poll();
            if(temp.neighbours!=null)
            {
                for(Road r:temp.neighbours)
                {
                    Crossing n = r.crossing;
                    int temp_dist = temp.dist + r.crossTime;
                    int traffic_check = temp_dist%(n.G+n.R);
                    temp_dist += (traffic_check<n.R&&traffic_check!=0)?(n.R-traffic_check):0; //traffic_check>=n.R if lights start red
                    if(temp_dist<n.dist)
                    {
                        n.dist = temp_dist;
                        n.prev = temp;
                    }
                }
            }
        }
        Map<String,Crossing> router = new HashMap<>();
        for(Crossing a:map)
            router.put(a.name+"",a);

        Crossing temp_route = this.goal;
        System.out.println("Route followed:");
        while(temp_route.prev!=null)
        {
            System.out.print(temp_route.name+"<-");
            temp_route = router.get(temp_route.prev.name+"");
        }
        System.out.print(s.name+"\n");
        return router.get(this.goal.name+"").dist;
        //System.out.println(queue.toString())
        //return 0;
    }

    int crosserGreedy(Crossing s)
    {
        System.out.println("Greedy");
        int totalTime = 0;
        PriorityQueue<Crossing> green = new PriorityQueue<>();
        PriorityQueue<Crossing> red = new PriorityQueue<>();
        //s.dist = 0;
        Crossing curr = s;
        while(curr.name!=this.goal.name)
        {
            System.out.print(curr.name+"->");
            if(curr.neighbours!=null)
            {
                //System.out.print("state1");
                //Crossing nearest;
                for(Road r:curr.neighbours)
                {
                    Crossing n = r.crossing;
                    int traffic_check = r.crossTime%(n.G+n.R);
                    if(traffic_check<n.R&&traffic_check!=0)
                    {
                        n.dist = r.crossTime+n.R-traffic_check;
                        red.add(n);
                    }
                    else
                    {
                        n.dist = r.crossTime;
                        green.add(n);
                    }
                }
                if(!green.isEmpty())
                {
                    curr = green.poll();
                    totalTime+=curr.dist;
                }
                else
                {
                    curr = red.poll();
                    totalTime+=curr.dist;
                }
                red.clear();
                green.clear();
            }
        }
        System.out.print(curr.name+"\n");
        return totalTime;
    }
}

class Crossing implements Comparable<Crossing>
{
    static int num = 0;
    char name;
    int index;
    Crossing prev;
    int dist;
    int R;int G; Road [] neighbours;boolean visited;
    Crossing()
    {
        this.R=5;
        this.G=5;
        this.visited = false;
    }
    Crossing(char a,int r, int g)
    {
        this.index = num++;
        this.prev = null;
        this.dist = 99999999;
        this.R = r;
        this.G = g;
        this.visited = false;
        this.name = a;
        //this.neighbours = n;
    }

    void addNeighbours(Road... n)
    {
        this.neighbours = n;
    }

    void addNeighboursArr(Road[] n)
    {
        this.neighbours = n;
    }


    @Override
    public int compareTo(Crossing b)
    {
        return Integer.compare(this.dist,b.dist);
    }

    @Override
    public String toString()
    {
        return ""+this.name+" dist "+this.dist+((this.prev!=null)?(" prev "+this.prev.name):"");
    }

}

class Road
{
    Crossing crossing;
    int crossTime;
    boolean traversed;
    Road(Crossing c,int ct)
    {
        this.crossing = c;
        this.crossTime = ct;
        this.traversed = false;
    }
}
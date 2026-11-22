// MiniC program to test addition
extern int print_int(int X);

// int global_arr[2][5];

// int function_with_array_param(int arr[10][5])
// {

// }

int MAX_SETS;

int numSets;

// Given index i, and an array, connections, containing m number of connections between n elements
// we want to output the set that element i belongs to

// Only valid for n > 100

int find(int i, int parent[101]){
    if (i == parent[i]){
        return i;
    } else {
        return (parent[i] = find(parent[i], parent));
    }
}

void unite(int i, int j, int parent[101]){
    int x;
    int y;

    x = find(i, parent);
    y = find(j, parent);

    if (x != y){

        if (x < y){
            parent[x] = y;
        } else {
            parent[y] = x;
        }

        numSets = numSets - 1;
    }
}

int union_find(int i, int n, int m, int connections[20]){
    int parent[101];
    
    int idx;
    { // We test arbitrary scoping
        int i;
        i = -57;

        {
            print_int(i);
        }

        {
            {
                int y;
                MAX_SETS = 100;
            }
        }
    }

    // y = 10;

    print_int(i);

    if (n > MAX_SETS){
        return -1;
    }

    numSets = n;

    idx = 1;

    // Unite 
    while (idx < m){
        unite(idx, connections[idx], parent);

        idx = idx + 1;
    }

    print_int(numSets);

    return find(i, parent);
}

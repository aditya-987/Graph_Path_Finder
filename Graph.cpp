#include "Graph.hpp"
#include "illegal_exception.hpp"
#include "Path_array.hpp"
#include <cstring>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

Graph::Graph() {
    this->node_list_size = 50;
    this->node_list_count = 0;
    this->node_list = new Node*[50];

    for( int i{0}; i < this->node_list_size; i++ ) {
        this->node_list[i] = nullptr;
    }
}

Graph::~Graph() {
    for( int i{0}; i < this->node_list_size; i++ ) {
        if( this->node_list[i] != nullptr ) {
            delete this->node_list[i];
            this->node_list[i] = nullptr;
        }
    }
    delete[] this->node_list;    
}


Node* Graph::find_node( int name ) {
    for( int i = 0; i < this->node_list_count; i++ ) {
        if( this->node_list[i] != nullptr && this->node_list[i]->get_name() == name ) {
            return this->node_list[i];
        }
    }
    return nullptr;
}


void Graph::resize_node_list() {
    int new_size = this->node_list_size * 2;
    Node** new_array = new Node*[new_size](); 

    for( int i = 0; i < this->node_list_count; i++ ) {
        new_array[i] = this->node_list[i];
    }

    delete[] this->node_list;
    this->node_list = new_array;
    this->node_list_size = new_size;
}


void Graph::load( std::fstream& fin ) {
    int a = 0;
    int b = 0;
    double d = 0.0;
    double s = 0.0;

    // Read line by line from the file
    std::string line;
    while( std::getline(fin, line) ) {
        std::istringstream iss(line);

        // Read the command and the parameters from the line
        if( ! ( iss >> a >> b >> d >> s ) ) {
            // Skip the current line and continue with the next one.
            continue; 
        }

        this->insert(a, b, d, s);
    }

    // Output success after loading the file
    std::cout << "success" << std::endl;
}


void Graph::insert( int a , int b , double d , double s ) {
    if( a > 500000 || b > 500000 || a <= 0 || b <= 0 || d <= 0 || s <= 0 ) {
        throw illegal_exception();
    }

    Node* node_a = this->find_node( a );
    Node* node_b = this->find_node( b );

    // Resize the node list if needed
    if( this->node_list_count >= this->node_list_size - 3 ) {
        resize_node_list();
    }

    // Add node A if not found
    if( node_a == nullptr ) {
        node_a = new Node( a );
        this->node_list[this->node_list_count++] = node_a;
    }

    // Add node B if not found
    if( node_b == nullptr ) {
        node_b = new Node( b );
        this->node_list[this->node_list_count++] = node_b;
    }

    //add the edge between A and B
    node_a->add_edge( a , b , d , s );
    node_b->add_edge( b , a , d , s );
}


bool Graph::print( int a ) {
    if( a > 500000 || a <= 0 ) {
        throw illegal_exception();
    }

    Node* node_a = this->find_node( a );
    if( node_a != nullptr ) {
        node_a->print_node();
        return true;
    }

    return false;
}


bool Graph::delete_node( int a ) {
    if( a > 500000 || a <= 0 ) {
        throw illegal_exception();
    }

    //return false if the graph is empty
    if( this->node_list_count == 0) {
        return false;
    }

    Node* node_to_delete = this->find_node( a );

    // If the node was not found, return false
    if( node_to_delete == nullptr ) {
        return false;
    }

    int index_to_delete = -1;
    for( int i{0}; i < this->node_list_count; i++ ) {
        if( this->node_list[i] == node_to_delete ) {
            index_to_delete = i;
            break;
        }
    }

    // Iterate over all nodes and remove edges pointing to node 'a'
    for( int i{0}; i < this->node_list_count; i++ ) {
        if( this->node_list[i] != nullptr ) {
            this->node_list[i]->remove_edge_to_node( a );
        }
    }

    // delete the node 
    if( node_to_delete != nullptr ) {
        delete node_to_delete;
        this->node_list[index_to_delete] = nullptr;
    }


    // Shift the nodes in the array to fill the gap
    for( int j = index_to_delete; j < this->node_list_count - 1; j++ ) {
        this->node_list[j] = this->node_list[j + 1];
    }
    this->node_list_count--;
    this->node_list[this->node_list_count] = nullptr;

    return true;
}


void Graph::expand_neighbours( Path* current_path , Path_array* visited , Path_array* explored ) {
    int last_node = current_path->get_last_node();
    double current_weight = current_path->get_weight();
    int current_count = current_path->get_count();

    Node* current_node = this->find_node( last_node );
    if( current_node == nullptr ) {
        return;
    }

    // find edges and number of edges connected to the last node
    Edge** current_edges = current_node->get_edge_list();
    int current_edge_count = current_node->get_edge_count();
    for( int i{0}; i < current_edge_count; i++ ) {
        int end_node = current_edges[i]->get_end_node();
        // if the end node of current edge is not in the visited array
        if( ! visited->last_node_in_path_array( end_node ) ) {
            // add new path to the explored array
            Path* new_path = new Path( current_path->get_path(), current_count , end_node , current_weight + current_edges[i]->get_weight() );
            explored->insert( new_path );
        }
    }
}


// Returns the winning path, or nullptr if none exists.
// The returned pointer is still owned by 'explored' -- the caller must read it
// BEFORE deleting the arrays, and must NOT delete it directly.
Path* Graph::find_shortest( int a , int b , Path_array* visited , Path_array* explored ) {
    explored->insert( new Path( a , 0 ) );

    while( explored->get_count() != 0 ) {
        // find min weight path in the explored array
        Path* current_path = explored->min_weight_path();
        if( current_path == nullptr || current_path->get_count() == 0 ) {
            break;
        }

        //if last node is the target node, hand it back to the caller
        if( current_path->get_last_node() == b ) {
            return current_path;
        }

        // move current path to visited and remove it from explored
        visited->insert( current_path );
        explored->remove_path( current_path );

        this->expand_neighbours( current_path , visited , explored );
    }

    return nullptr;
}


void Graph::path( int a , int b ) {
    if( a > 500000 || b > 500000 || a <= 0 || b <= 0 ) {
        throw illegal_exception();
    }

    //return false if the graph is empty
    if( this->node_list_count == 0 ) {
        std::cout << "failure" << std::endl;
        return;
    }

    Path_array* visited = new Path_array();
    Path_array* explored = new Path_array();

    Path* result = this->find_shortest( a , b , visited , explored );

    if( result != nullptr ) {
        result->print();
    } else {
        //there is no connection between a and b
        std::cout << "failure" << std::endl;
    }

    delete visited;
    delete explored;
}


bool Graph::traffic( int a , int b , double A ) {
    if( a > 500000 || b > 500000 || a <= 0 || b <= 0 ) {
        throw illegal_exception();
    }

    if( A > 1 || A < 0 ) {
        return false;
    }

    bool found_a = false;
    bool found_b = false;

    Node* node_a = this->find_node( a );
    Node* node_b = this->find_node( b );

    if( node_a != nullptr ) {
        found_a = node_a->update_edge( b , A );
    }
    if( node_b != nullptr ) {
        found_b = node_b->update_edge( a , A );
    }

    if( found_a && found_b ) {
        return true;
    }

    return false;
}

bool Graph::update( std::fstream& fin ) {
    int a = 0;
    int b = 0;
    double A = 0.0;
    bool update_found = false;
    bool valid_traffic = false;

    // Read line by line from the file
    std::string line;
    while( std::getline(fin, line) ) {
        std::istringstream iss(line);

        // Read the command and the parameters from the line
        if( ! ( iss >> a >> b >> A ) ) {
            // Skip the current line and continue with the next one.
            continue; 
        }

        //find node a
        Node* node_a = this->find_node( a );

        //node was found
        if( node_a != nullptr ) {
            Edge* current_edge = node_a->find_edge_to_node( b );
            if( current_edge != nullptr && current_edge->get_adjustment_factor() != A ) {
                //update the adjustment factor and set update found to true.
                valid_traffic = traffic( a , b , A );
                update_found = true;
            }
        }
    }

    if( update_found && valid_traffic ) {
        return true;
    } else {
        return false;
    }
}


void Graph::lowest( int a , int b ) {
    if( a > 500000 || b > 500000 || a <= 0 || b <= 0 ) {
        throw illegal_exception();
    }

    if( this->node_list_count == 0 ) {
        std::cout << "failure" << std::endl;
        return;
    }

    Path_array* visited = new Path_array();
    Path_array* explored = new Path_array();

    Path* result = this->find_shortest( a , b , visited , explored );

    if( result != nullptr ) {
        std::cout << "lowest is " << result->get_weight() << std::endl;
    } else {
        //there is no connection between a and b
        std::cout << "failure" << std::endl;
    }

    delete visited;
    delete explored;
}


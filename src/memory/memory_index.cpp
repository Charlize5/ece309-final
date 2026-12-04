// src/memory/memory_index.cpp — YOU IMPLEMENT. Spec §4.3.

#include "memory/memory_index.h"

MemoryIndex::~MemoryIndex() {
    // TODO: free every node (post-order: both children before the node).
    //:(
    //(void)root_;
    (void)clear(); //call to free
}

bool MemoryIndex::insert(MemoryRecord rec) {
    // TODO: walk down from root_ (smaller ids left, larger right). Equal id:
    // return false and change nothing. Otherwise attach a new Node where the
    // walk fell off the tree, ++count_, return true.
    // Clue: memory ids arrive as 1, 2, 3, ..., so the tree is one long right
    // spine. A loop handles 5,000 nodes easily; so does recursion.
    //i dont need the helper here, too small

    if (root_ == nullptr) {
        root_ = new Node{std::move(rec), nullptr, nullptr};
        ++count_; //iterate
        return true;
    }
    Node* parent = nullptr;
    Node* current = root_;
     while (current != nullptr) {
        parent = current;
        if (rec.id == current->rec.id) { // if the id already exists, return false
            return false;
        } else if (rec.id < current->rec.id) { // if the new id is smaller, go left
            current = current->left;
        } else {
            current = current->right;
        }
    }
    Node* new_node = new Node{std::move(rec), nullptr, nullptr};
     if (new_node->rec.id < parent->rec.id) {
        parent->left = new_node;
    } else {
        parent->right = new_node;
    }
    ++count_;
    return true;//return true if the record was successfully inserted
}

const MemoryRecord* MemoryIndex::find(std::uint64_t id) const {
    // TODO
   // (void)id; nuh uh

   const Node* curr = root_;
    while (curr != nullptr) {
        if (id == curr->rec.id) {
            return &curr->rec;
        } else if (id < curr->rec.id) {
            curr = curr->left;
        } else {
            curr = curr->right;
        }
    }
    return nullptr;
}

bool MemoryIndex::remove(std::uint64_t id) {
    // TODO: leaf, one child, two children (use the in-order successor or
    // predecessor). Spec Appendix C draws all three.

    // Clue: the successor (leftmost node of the right subtree) has no left
    // child but MAY have a right child: that child takes its place.
    // Clue: --count_ exactly once per successful remove. Counting inside
    // the helper AND here double-counts the two-children case.
    // Clue: when the removed node is the root, root_ itself must change.
    // (void)id; ill write it here thanks

    bool removed = false;
    root_ = remove_node(root_, id, &removed);
    if (removed) {
        --count_; //decrement
      
    }
      return removed; //return true if the record was successfully removed

   
}

std::size_t MemoryIndex::size() const noexcept { return count_; }

std::size_t MemoryIndex::height() const {
    // TODO: empty tree = 0, one node = 1, otherwise 1 + the taller child.
    return height_of(root_); //easy swap
}

void MemoryIndex::for_each_in_order(const std::function<void(const MemoryRecord&)>& fn) const {
    // TODO: left subtree, then fn(node->rec), then right subtree.
    in_order(root_, fn); //easy swap
}

void MemoryIndex::clear() { //clear or destory
    // TODO
    // Clue: after freeing the nodes, set root_ = nullptr and count_ = 0, or
    // the destructor frees them a second time.
    destroy(root_);
    root_ = nullptr;
    count_ = 0; //same behavior
}

void MemoryIndex::in_order(const Node* n, const std::function<void(const MemoryRecord&)>& fn) {
    if (n == nullptr) return;
    in_order(n->left, fn);
    fn(n->rec);
    in_order(n->right, fn);
} //helps with call in ascending order, these are not default behaviors

void MemoryIndex::destroy(Node* n) {
    if (n == nullptr) return;
    destroy(n->left);
    destroy(n->right);
    delete n; //same helper 
}

std:: size_t MemoryIndex::height_of(const Node* n) {
    if (n == nullptr) return 0; //empty tree = 0
    return 1 + std::max(height_of(n->left), height_of(n->right)); 
}// return for the taller child

//child case function::
//3 children node**???!
MemoryIndex::Node* MemoryIndex::remove_node(Node* n, std::uint64_t id, bool* removed) {
    if (n == nullptr) {
        return nullptr;
    }

    if (id < n->rec.id) {
        n->left = remove_node(n->left, id, removed);
        return n;
    }
    if (id > n->rec.id) {
        n->right = remove_node(n->right, id, removed);
        return n;
    }

    // Found the node to delete
    *removed = true;

    // Case 1 & 2: zero or one child
    if (n->left == nullptr) {
        Node* right_child = n->right;
        delete n;
        return right_child;
    }
    if (n->right == nullptr) {
        Node* left_child = n->left;
        delete n;
        return left_child;
    }

    // Case 3: two children — replace with in-order successor (smallest in right subtree)
    Node* successor = n->right;
    while (successor->left != nullptr) {
        successor = successor->left;
    }
    n->rec = std::move(successor->rec);
    bool dummy = false;
    n->right = remove_node(n->right, n->rec.id, &dummy);
    return n;
}

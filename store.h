// Tipo, estructura, molde
typedef struct Batch {
	int id;
	int cost; // tienda pago
	int quantity;
	struct Batch* next;
} Batch;

typedef struct Product {
	char id[16];
	char name[32];
	int price; // cliente paga
	struct Batch* firstBatch;
	struct Product* next;
} Product;

Product* find_product(Product* head, char* pid);

typedef struct CartItem {
	char id[16];
	int quantity;
	struct CartItem* next;
} CartItem;

typedef struct Cart {
	char id[16];
	struct CartItem* firstItem;
	struct Cart* next;
} Cart;


// function prototype / declaration 
// dice el nombre lo que entra y lo que sale

Cart* find_cart(Cart* head, char* cid);

int get_stock(Product* p);
int take_fifo(Product* p, int qty);
void free_products(Product* head);
void free_carts(Cart* head);
// definitions
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

Product* find_product(Product* head, char* pid) {
	Product* p = head;
	while (p != NULL) {
		if (strcmp(p->id, pid) == 0) {
			return p; // ¡lo encontré!
		}
		p = p->next;
	}
	return NULL; // no estaba
}

Cart* find_cart(Cart* head, char* cid) {
	Cart* c = head;
	while (c != NULL) {
		if (strcmp(c->id, cid) == 0) {
			return c;
		}
		c = c->next;
	}
	return NULL;
}

int get_stock(Product* p) { // cuantos productos hay en el desposito 
	int stock = 0;
	Batch* b = p->firstBatch;
	while (b != NULL) {
		stock = stock + b->quantity;
		b = b->next;
	}
	return stock;
}

int take_fifo(Product* p, int qty) { // qty es cuantas UNIDADES me falta sacar
	int cost = 0;
	while (qty > 0) {
		Batch* b = p->firstBatch;
		int take = qty;
		if (b->quantity < take) { // quantity son las UNIDADES que tiene la caja	
			take = b->quantity;
		}
		b->quantity = b->quantity - take;
		cost = cost + take * b->cost;
		qty = qty - take;
		if (b->quantity == 0) {
			p->firstBatch = b->next;
			free(b);
		}
	} 
	return cost;
}

// tira todos los productos y sus cajas
void free_products(Product* head) {
	Product* p = head;
	while (p != NULL) {
		Batch* b = p->firstBatch;
		while (b != NULL) {
			Batch* tmpB = b->next;   // guardo la siguiente antes de tirar
			free(b);
			b = tmpB;
		}
		Product* tmpP = p->next;
		free(p);
		p = tmpP;
	}
}

// tira todos los carritos y sus renglones
void free_carts(Cart* head) {
	Cart* c = head;
	while (c != NULL) {
		CartItem* it = c->firstItem;
		while (it != NULL) {
			CartItem* tmpI = it->next;
			free(it);
			it = tmpI;
		}
		Cart* tmpC = c->next;
		free(c);
		c = tmpC;
	}
}
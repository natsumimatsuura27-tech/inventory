	#define _CRT_SECURE_NO_WARNINGS
	#include <stdio.h>
	#include <stdlib.h>
	#include <string.h>
	#include "store.h"

	int main() {
		char cmd[20]; // comando
		Product* products = NULL; // tienda, import agg
		Cart* carts = NULL; // fila de carritos
		int revenue = 0, cogs = 0, giftCost = 0; // ingresos, costo de lo vendido, costo de los regalos DINERO
		int nextBatch = 1; // id del prox lote
		char promoA[16] = "", promoB[16] = "";  // promo: si compras promoN de A... texto 
		int promoN = 0, promoP = 100;           // ...B sale al promoP% nro
									
		while (scanf("%s", cmd) == 1) {
			if (strcmp(cmd, "QUIT") == 0) {
				printf("BYE\n"); // salir del bucle
				break;
			}
			else if (strcmp(cmd, "SAVE") == 0) {
				char name[130];
				scanf("%s", name);
				FILE* f = fopen(name, "w");
				if (f == NULL) {
					printf("ERR FILE_OPEN\n");
				}
				else {
					fprintf(f, "NEXT_BATCH %d\n", nextBatch);

					// PRODUCTS: contar, y despues 2 lineas por producto
					int count = 0;
					Product* p = products;
					while (p != NULL) {
						count++;
						p = p->next;
					}
					fprintf(f, "PRODUCTS %d\n", count);
					p = products;
					while (p != NULL) {
						if (p->price == 0) {
							fprintf(f, "%s -1\n", p->id);      // sin precio = -1
						}
						else {
							fprintf(f, "%s %d\n", p->id, p->price);
						}
						fprintf(f, "%s\n", p->name);
						p = p->next;
					}

					// PROMO: 0 o 1
					if (strcmp(promoA, "") == 0) {
						fprintf(f, "PROMO 0\n");
					}
					else {
						fprintf(f, "PROMO 1\n");
						fprintf(f, "%s %d %s %d\n", promoA, promoN, promoB, promoP);
					}

					fprintf(f, "TOTALS %d %d %d\n", revenue, cogs, giftCost);

					// BATCHES: contar, y despues 1 linea por caja
					count = 0;
					p = products;
					while (p != NULL) {
						Batch* b = p->firstBatch;
						while (b != NULL) {
							count++;
							b = b->next;
						}
						p = p->next;
					}
					fprintf(f, "BATCHES %d\n", count);
					p = products;
					while (p != NULL) {
						Batch* b = p->firstBatch;
						while (b != NULL) {
							fprintf(f, "%s %d %d %d\n", p->id, b->id, b->quantity, b->cost);
							b = b->next;
						}
						p = p->next;
					}

					fclose(f);
					printf("OK SAVE\n");
				}
			}
			else if (strcmp(cmd, "LOAD") == 0) {
				char name[130];
				scanf("%s", name);
				FILE* f = fopen(name, "r");
				if (f == NULL) {
					printf("ERR FILE_OPEN\n");
				}
				else {
					// tirar todo lo viejo
					free_products(products);
					products = NULL;
					free_carts(carts);
					carts = NULL;

					char word[32];   // para leer las palabras NEXT_BATCH, PRODUCTS...
					int count;

					// NEXT_BATCH
					fscanf(f, "%s %d", word, &nextBatch);

					// PRODUCTS (ya vienen en orden de ID: pego al final)
					fscanf(f, "%s %d", word, &count);
					Product* last = NULL;
					for (int i = 0; i < count; i++) {
						Product* prod = malloc(sizeof(Product));
						fscanf(f, "%s %d", prod->id, &prod->price);
						if (prod->price == -1) {
							prod->price = 0;                   // -1 = sin precio
						}
						int ch = fgetc(f);                     // salto el \n
						if (ch == '\r') {
							fgetc(f);                          // archivo de Windows (\r\n)
						}
						fgets(prod->name, 32, f);              // el nombre puede tener espacios
						prod->name[strcspn(prod->name, "\r\n")] = '\0';  // le quito el \n
						prod->firstBatch = NULL;
						prod->next = NULL;
						if (last == NULL) {
							products = prod;
						}
						else {
							last->next = prod;
						}
						last = prod;
					}

					// PROMO
					fscanf(f, "%s %d", word, &count);
					if (count == 1) {
						fscanf(f, "%s %d %s %d", promoA, &promoN, promoB, &promoP);
					}
					else {
						strcpy(promoA, "");
						strcpy(promoB, "");
						promoN = 0;
						promoP = 100;
					}

					// TOTALS
					fscanf(f, "%s %d %d %d", word, &revenue, &cogs, &giftCost);

					// BATCHES (cada caja al final de su producto)
					fscanf(f, "%s %d", word, &count);
					for (int i = 0; i < count; i++) {
						char pid[16];
						Batch* b = malloc(sizeof(Batch));
						fscanf(f, "%s %d %d %d", pid, &b->id, &b->quantity, &b->cost);
						b->next = NULL;
						Product* prod = find_product(products, pid);
						if (prod->firstBatch == NULL) {
							prod->firstBatch = b;
						}
						else {
							Batch* lastB = prod->firstBatch;
							while (lastB->next != NULL) {
								lastB = lastB->next;
							}
							lastB->next = b;
						}
					}

					fclose(f);
					printf("OK LOAD\n");
				}
			}

			else if (strcmp(cmd, "IMPORT") == 0) {
				char name[130];
				char line[200];
				scanf("%s", name);
				FILE* f = fopen(name, "r");
				if (f != NULL) {
					int total = 0;

					while (fgets(line, 200, f) != NULL) {
						char* p = strstr(line, "###");
						*p = '\0';
						char* name = p + 3;
						char* pid = line;

						p = strstr(name, "@@@");
						*p = '\0';
						char* qty = p + 3;

						p = strstr(qty, "&&&");
						*p = '\0';
						char* unit_cost = p + 3;

						int quantity = atoi(qty);
						int unitCost = atoi(unit_cost);

						Product* prod = find_product(products, pid);

						if (prod == NULL) {
							prod = malloc(sizeof(Product));
							strcpy(prod->id, pid);
							strcpy(prod->name, name);
							prod->price = 0;
							prod->firstBatch = NULL;
							prod->next = NULL;
							Product* prev = NULL; // puntero de atras todavia en ningun lado	
							Product* cur = products; // puntero de adelante en el primero
							while (cur != NULL && strcmp(cur->id, prod->id) < 0) {
								prev = cur; // el de atras avanza
								cur = cur->next; // el de adelante avanza
							}
							prod->next = cur;
							if (prev == NULL) {
								products = prod;
							}
							else {
								prev->next = prod;
							}
						}
						Batch* b = malloc(sizeof(Batch));
						b->id = nextBatch;
						nextBatch++;
						b->quantity = quantity;
						b->cost = unitCost;
						b->next = NULL;
						if (prod->firstBatch == NULL) {
							prod->firstBatch = b;
						}
						else {
							Batch* last = prod->firstBatch;
							while (last->next != NULL) {
								last = last->next;
							}
							last->next = b;
						}
						total++;
					}
					printf("OK IMPORT %d\n", total);
					fclose(f);
				}
				else {
					printf("ERR FILE_OPEN\n");
				}
			}
			else if (strcmp(cmd, "QUERY") == 0) {
				char pid[16];
				scanf("%s", pid);
				Product* prod = find_product(products, pid);
				if (prod == NULL) {
					printf("ERR NO_PRODUCT\n");
				}
				else {
					int stock = 0;
					Batch* b = prod->firstBatch;
					while (b != NULL) {
						stock = stock + b->quantity;
						b = b->next;
					}
					if (prod->price == 0) {
						printf("QUERY %s %s price=none stock=%d\n", prod->id, prod->name, stock);
					}
					else {
						printf("QUERY %s %s price=%d stock=%d\n", prod->id, prod->name, prod->price, stock);
					}
					b = prod->firstBatch;
					while (b != NULL) {
						printf("  #%d qty=%d cost=%d\n", b->id, b->quantity, b->cost);
						b = b->next;
					}

				}
			}
			else if (strcmp(cmd, "PRICE") == 0) {
				char pid[30];
				int p = 0;
				scanf("%s %d", pid, &p);
				Product* prod = find_product(products, pid);
				if (prod == NULL) {
					printf("ERR NO_PRODUCT\n");
				}
				else {
					prod->price = p;
					printf("OK PRICE %s %d\n", prod->id, prod->price);
				}
			}
			else if (strcmp(cmd, "REPORT") == 0) {
				printf("REPORT\n");
				Product* p = products;
				while (p != NULL) {
					int stock = 0;
					int value = 0;
					Batch* b = p->firstBatch;
					while (b != NULL) {
						stock = stock + b->quantity;
						value = value + b->quantity * b->cost;   // unidades × costo
						b = b->next;
					}
					if (stock > 0) {
						printf("  %s stock=%d value=%d\n", p->id, stock, value);
					}
					p = p->next;
				}
				printf("REVENUE %d\n", revenue);                      // ingresos
				printf("COGS %d\n", cogs);                            // costo de lo vendido
				printf("GIFTCOST %d\n", giftCost);                    // costo de los regalos
				printf("PROFIT %d\n", revenue - cogs - giftCost);     // ganancia
			}
			else if (strcmp(cmd, "CART") == 0) {
				char cid[16];
				scanf("%s", cid);
				Cart* c = malloc(sizeof(Cart));
				strcpy(c->id, cid);
				c->firstItem = NULL;
				c->next = carts;
				carts = c;
				printf("OK CART %s\n", cid);
			}
			else if (strcmp(cmd, "ADD") == 0) {
				char cid[16], pid[16];
				int qty; // cuanto unidades agrego ahora
				scanf("%s %s %d", cid, pid, &qty);
				Cart* c = find_cart(carts, cid);
				if (c == NULL) {
					printf("ERR NO_CART\n");
				}
				else if (find_product(products, pid) == NULL) {
					printf("ERR NO_PRODUCT\n");
				}
				else {
					CartItem* it = c->firstItem;
					while (it != NULL && strcmp(it->id, pid) != 0) { // segui mientras sea diferente a lo que busco
						it = it->next;
					}
					if (it == NULL) {
						it = malloc(sizeof(CartItem));
						strcpy(it->id, pid);
						it->quantity = 0; // total de unidades de este producto en el carrito
						it->next = c->firstItem;
						c->firstItem = it;
					}
					it->quantity = it->quantity + qty;
					printf("OK ADD %s %s %d\n", cid, pid, it->quantity);
				}
			}
			else if (strcmp(cmd, "CHECKOUT") == 0) {
				char cid[16];
				scanf("%s", cid);
				Cart* c = find_cart(carts, cid);
				if (c == NULL) {
					printf("ERR NO_CART\n");
				}
				else {
					// revisar errores
					int error = 0;
					Product* p = products; // p es un dedo que apunta al primero y camina
					while (p != NULL && error == 0) {
						CartItem* it = c->firstItem;
						while (it != NULL && strcmp(it->id, p->id) != 0) {
							it = it->next;
						}
						if (it != NULL) {
							if (p->price == 0) {
								printf("ERR NO_PRICE\n");
								error = 1;
							}
							else if (get_stock(p) < it->quantity) {
								printf("ERR INSUFFICIENT %s\n", p->id);
								error = 1;
							}
						}
						p = p->next;
					}

					if (error == 0) {
						// cuantas unidades de A hay en el carrito (para la promo)
						int qtyA = 0;
						CartItem* ia = c->firstItem;
						while (ia != NULL) {
							if (strcmp(ia->id, promoA) == 0) {
								qtyA = ia->quantity;
							}
							ia = ia->next;
						}

						// recibo: precio (con promo si toca) y sacar de las cajas
						printf("RECEIPT %s\n", cid);
						int total = 0, cost = 0;
						p = products;
						while (p != NULL) {
							CartItem* it = c->firstItem;
							while (it != NULL && strcmp(it->id, p->id) != 0) {
								it = it->next;
							}
							if (it != NULL) {
								int P = 100;                                         // sin descuento
								if (strcmp(p->id, promoB) == 0 && qtyA >= promoN) {
									P = promoP;                                      // con descuento
								}
								int sub = (p->price * it->quantity * P + 50) / 100; // redondeo
								if (P == 100) {
									printf("  %s x%d @%d = %d\n", p->id, it->quantity, p->price, sub);
								}
								else {
									printf("  %s x%d @%d *%d%% = %d\n", p->id, it->quantity, p->price, P, sub);
								}
								total = total + sub;
								cost = cost + take_fifo(p, it->quantity);
							}
							p = p->next;
						}
						printf("TOTAL %d\n", total);
						printf("COST %d\n", cost);

						// regalos: 1 por cada 1000
						int gifts = total / 1000;
						int given = 0, gcost = 0;
						while (given < gifts) {
							Product* best = NULL;            // el mejor hasta ahora (post-it)
							p = products;
							while (p != NULL) {
								if (p->price > 0 && p->firstBatch != NULL) {
									if (best == NULL || p->price - p->firstBatch->cost < best->price - best->firstBatch->cost) {
										best = p;
									}
								}
								p = p->next;
							}
							if (best == NULL) {
								break;                       // no hay nada para regalar
							}
							printf("GIFT %s @%d\n", best->id, best->firstBatch->cost);
							gcost = gcost + take_fifo(best, 1);
							given++;
						}
						if (given == 0) {
							printf("GIFT none\n");
						}
						if (given < gifts) {
							printf("GIFT_SHORT %d\n", gifts - given);
						}

						// totales
						printf("PROFIT %d\n", total - cost - gcost);
						revenue = revenue + total;
						cogs = cogs + cost;
						giftCost = giftCost + gcost;
					}

					// cerrar el carrito (siempre)
					if (carts == c) {
						carts = c->next;
					}
					else {
						Cart* prev = carts;
						while (prev->next != c) {
							prev = prev->next;
						}
						prev->next = c->next;
					}
					CartItem* it = c->firstItem;
					while (it != NULL) {
						CartItem* tmp = it->next;
						free(it);
						it = tmp;
					}
					free(c);
				}
			}
			else if (strcmp(cmd, "PROMO") == 0) {
				scanf("%s %d %s %d", promoA, &promoN, promoB, &promoP);
				printf("OK PROMO\n");
			}
		}
		free_products(products);
		free_carts(carts);
			return 0;
	}
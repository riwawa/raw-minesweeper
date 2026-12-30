#ifndef HASHMAP_H
#define HASHMAP_H

#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stddef.h>

typedef struct hashmap_entry {
	uint64_t key;
	void *val;
	struct hashmap_entry *next;
} hashmap_entry_t;

typedef struct {
	hashmap_entry_t **buckets;
	size_t capacidade;
	size_t len;
} hashmap_t;

static inline uint64_t hash_coord(int x, int y) {
	return ((uint64_t)(uint32_t)x<<32) | (uint32_t)y;
}


static inline int hash_table_init(hashmap_t *h, size_t capacidade){
	if(!h || capacidade==0) return 1;
	h->capacidade = capacidade;
	h->len = 0;

	h->buckets = calloc(capacidade, sizeof(hashmap_entry_t *));
	if(!h->buckets) return 1;
	return 0;
}

static inline void print_table(hashmap_t *h){
	if(!h) return;
	for (size_t i = 0 ; i < h->capacidade; i++) {
		if(h->buckets[i] == NULL) {
			printf("\t%zu\t---\n", i);
		} else {
			printf("\t%zu\t\n", i);

			hashmap_entry_t *entry = h->buckets[i];
			while (entry!=NULL){
				printf("[key: %lu] -> ", (unsigned long)entry->key);
				entry=entry->next;
			}
			printf("NULL\n");
		}
	}
}

static inline bool hash_table_insert(hashmap_t *map, int x, int y, void *val){
	if(!map || map->capacidade == 0) return false;
	uint64_t key = hash_coord(x,y);
	size_t index = key%map->capacidade;

	hashmap_entry_t *p = malloc(sizeof(hashmap_entry_t));
	if(!p) return false;
	
	p->key = key;
	p->val = val;

	p->next = map->buckets[index];
	map->buckets[index]=p;
	map->len++;

	return true;
}

static inline void *hashmap_get(hashmap_t *map, int x, int y){
	if(!map) return NULL;
	uint64_t key = hash_coord(x,y);
	size_t index = key%map->capacidade;

	hashmap_entry_t *entry = map->buckets[index];

	while(entry!=NULL) {
		if(entry->key == key) {
			return entry->val;
		}
		entry = entry->next;
	}
	return NULL;
}

static inline void hashmap_destroy(hashmap_t *map){
	if(!map || !map->buckets)return;
	for(size_t i = 0 ; i < map->capacidade ; i++) {
		hashmap_entry_t *entry = map->buckets[i];
		while(entry!=NULL) {
			hashmap_entry_t *tmp = entry;
			entry = entry->next;
			free(tmp);
		}
	}
	free(map->buckets);
	map->buckets=NULL;
	map->capacidade=0;
	map->len=0;
}

#endif

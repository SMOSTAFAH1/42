#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

typedef struct node {
    enum {
        ADD,
        MULTI,
        VAL
    }   type;
    int val;
    struct node *l;
    struct node *r;
}   node;

node *new_node(node n)
{
	node *ret = calloc(1, sizeof(n));
	if (!ret)
		return (NULL);
	*ret = n;
	return (ret);
}

void destroy_tree(node *n)
{
	if (!n)
		return;
	if (n->type != VAL)
	{
		destroy_tree(n->l);
		destroy_tree(n->r);
	}
	free(n);
}

void unexpected(char c)
{
	if (c)
		printf("Unexpected token '%c'\n", c);
	else
		printf("Unexpected end of input\n");
}

int eval_tree(node *tree)
{
	switch (tree->type)
	{
		case ADD:
			return (eval_tree(tree->l) + eval_tree(tree->r));
		case MULTI:
			return (eval_tree(tree->l) * eval_tree(tree->r));
		case VAL:
			return (tree->val);
	}
	return (0);
}

node *parse_add(char **s);

node *parse_val(char **s) {
	node *res;
	if (**s == '(') {
		(*s)++;
		res = parse_add(s);
		if (!res) return NULL;
		if (**s != ')')
			return (unexpected(**s), destroy_tree(res), NULL);
		(*s)++;
		return res;
	}
	if (!isdigit(**s)) return (unexpected(**s), NULL);
	res = new_node((node){VAL, **s - '0', NULL, NULL});
	if (!res) return (NULL);
	(*s)++;
	return res;
}

node *parse_mul(char **s) {
	node *l = parse_val(s);
	if (!l) return NULL;
	while (**s == '*') {
		(*s)++;
		node *r = parse_val(s);
		if (!r) return (destroy_tree(l), NULL);
		node *tmp = new_node((node){MULTI, 0, l, r});
		if (!tmp) return (destroy_tree(l), destroy_tree(r), NULL);
		l = tmp;
	}
	return l;
}

node *parse_add(char **s) {
	node *l = parse_mul(s);
	if (!l) return NULL;
	while (**s == '+') {
		(*s)++;
		node *r = parse_mul(s);
		if (!r) return (destroy_tree(l), NULL);
		node *tmp = new_node((node){ADD, 0, l, r});
		if (!tmp) return (destroy_tree(l), destroy_tree(r), NULL);
		l = tmp;
	}
	return l;
}

int main(int argc, char **argv)
{
	if (argc != 2)
		return (1);
	char *s = argv[1];
	node *tree = parse_add(&s);
	if (!tree)
		return (1);
	if (*s)
		return (unexpected(*s), destroy_tree(tree), 1);
	printf("%d\n", eval_tree(tree));
	destroy_tree(tree);
	return (0);
}

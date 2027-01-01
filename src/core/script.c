/*
 * This file is part of libdom.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 */

#include <string.h>
#include <strings.h>

#include <dom/core/script.h>
#include <dom/core/string.h>

#include "core/attr.h"
#include "core/document.h"
#include "core/element.h"
#include "core/node.h"
#include "utils/list.h"

#define NODE(n) ((dom_node_internal *)(n))

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_parent(struct dom_node *node)
{
	return (struct dom_node *)NODE(node)->parent;
}

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_first(struct dom_node *node)
{
	return (struct dom_node *)NODE(node)->first_child;
}

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_last(struct dom_node *node)
{
	return (struct dom_node *)NODE(node)->last_child;
}

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_previous(struct dom_node *node)
{
	return (struct dom_node *)NODE(node)->previous;
}

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_next(struct dom_node *node)
{
	return (struct dom_node *)NODE(node)->next;
}

/* exported function documented in dom/core/script.h */
dom_node_type dom_script_type(struct dom_node *node)
{
	return NODE(node)->type;
}

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_owner(struct dom_node *node)
{
	return NODE(node)->type == DOM_DOCUMENT_NODE ? node :
			(struct dom_node *)NODE(node)->owner;
}

/* exported function documented in dom/core/script.h */
struct dom_string *dom_script_name(struct dom_node *node)
{
	return NODE(node)->name;
}

/* exported function documented in dom/core/script.h */
struct dom_string *dom_script_prefix(struct dom_node *node)
{
	return NODE(node)->prefix;
}

/* exported function documented in dom/core/script.h */
struct dom_string *dom_script_namespace(struct dom_node *node)
{
	return NODE(node)->namespace;
}

/* exported function documented in dom/core/script.h */
void *dom_script_object(struct dom_node *node)
{
	return NODE(node)->script_object;
}

/* exported function documented in dom/core/script.h */
void dom_script_set_object(struct dom_node *node, void *object)
{
	NODE(node)->script_object = object;
}

/* exported function documented in dom/core/script.h */
void *dom_script_box(struct dom_node *node)
{
	return NODE(node)->box;
}

/* exported function documented in dom/core/script.h */
void dom_script_set_box(struct dom_node *node, void *box)
{
	NODE(node)->box = box;
}

/** Number of changes of nodes so far. */
static uint32_t now = 1;

/** Number of shadow roots that were made. */
static uint32_t shadows;

/* exported variable documented in core/node.h */
uint32_t _dom_slot_time = 1;

/** Tell if a node is a slot element. */
static bool is_slot(const dom_node_internal *n)
{
	return n->type == DOM_ELEMENT_NODE && n->name != NULL &&
			dom_string_byte_length(n->name) == 4 &&
			strcasecmp(dom_string_data(n->name), "slot") == 0;
}

/* exported function documented in dom/core/script.h */
bool dom_script_is_slot(struct dom_node *node)
{
	return is_slot(NODE(node)) && NODE(dom_script_root(node))->host !=
			NULL;
}

/* exported function documented in dom/core/script.h */
bool dom_script_has_shadows(void)
{
	return shadows > 0;
}

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_shadow(struct dom_node *node)
{
	return (struct dom_node *)NODE(node)->shadow;
}

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_host(struct dom_node *node)
{
	return (struct dom_node *)NODE(node)->host;
}

/* exported function documented in dom/core/script.h */
void dom_script_set_shadow(struct dom_node *element, struct dom_node *root)
{
	NODE(element)->shadow = (dom_node_internal *)dom_node_ref(root);
	NODE(root)->host = NODE(element);
	if (NODE(root)->pending_list.prev != &NODE(root)->pending_list)
		dom_node_remove_pending(NODE(root));
	shadows++;
	_dom_slot_time++;
	dom_script_change(element);
}

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_root(struct dom_node *node)
{
	while (NODE(node)->parent != NULL)
		node = (struct dom_node *)NODE(node)->parent;
	return node;
}

/** Tell if an attribute has a value. No attribute is the same as "". */
static bool has_text(dom_node_internal *n, const char *name, size_t length,
		struct dom_string *value)
{
	struct dom_string *own = n->type != DOM_ELEMENT_NODE ? NULL :
			dom_script_attribute((struct dom_element *)n, name,
			length);
	size_t a = own == NULL ? 0 : dom_string_byte_length(own);
	size_t b = value == NULL ? 0 : dom_string_byte_length(value);

	return a == b && (a == 0 || memcmp(dom_string_data(own),
			dom_string_data(value), a) == 0);
}

/* exported function documented in dom/core/script.h */
void dom_script_set_shadow_kind(struct dom_node *root, unsigned int kind)
{
	NODE(root)->slot_time = kind;
}

/* exported function documented in dom/core/script.h */
unsigned int dom_script_shadow_kind(struct dom_node *root)
{
	return NODE(root)->slot_time;
}

/* exported function documented in dom/core/script.h */
void dom_script_assign_slot(struct dom_node *node, struct dom_node *slot)
{
	NODE(node)->slot = NODE(slot);
	NODE(node)->slot_time = 0;
	_dom_slot_time++;
	dom_script_change(node);
	if (slot != NULL)
		dom_script_change(slot);
}

/** Tell if a node, that may not exist any more, is a slot below another. */
static bool has_slot(dom_node_internal *parent, const dom_node_internal *slot)
{
	dom_node_internal *n;

	for (n = parent->first_child; n != NULL; n = n->next)
		if ((n == slot && is_slot(n)) || has_slot(n, slot))
			return true;
	return false;
}

/** Find the first slot with a name below a node. */
static dom_node_internal *find_slot(dom_node_internal *parent,
		struct dom_string *name)
{
	dom_node_internal *n, *found = NULL;

	for (n = parent->first_child; n != NULL && found == NULL;
			n = n->next) {
		if (is_slot(n) && has_text(n, "name", 4, name))
			return n;
		found = find_slot(n, name);
	}
	return found;
}

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_slot(struct dom_node *node)
{
	dom_node_internal *n = NODE(node), *host = n->parent;
	struct dom_string *name = NULL;

	if (host == NULL || host->shadow == NULL ||
			(n->type != DOM_ELEMENT_NODE &&
			n->type != DOM_TEXT_NODE &&
			n->type != DOM_CDATA_SECTION_NODE))
		return NULL;
	if (host->shadow->slot_time & DOM_SCRIPT_MANUAL_SLOTS)
		return n->slot != NULL && has_slot(host->shadow, n->slot) ?
				(struct dom_node *)n->slot : NULL;
	if (n->slot_time != _dom_slot_time) {
		if (n->type == DOM_ELEMENT_NODE)
			name = dom_script_attribute((struct dom_element *)n,
					"slot", 4);
		n->slot = find_slot(host->shadow, name);
		n->slot_time = _dom_slot_time;
	}
	return (struct dom_node *)n->slot;
}

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_outer(struct dom_node *node)
{
	dom_node_internal *n = NODE(node);

	return (struct dom_node *)(n->parent != NULL ? n->parent : n->host);
}

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_shown_parent(struct dom_node *node)
{
	dom_node_internal *parent = NODE(node)->parent;

	if (shadows == 0 || parent == NULL)
		return (struct dom_node *)parent;
	if (parent->shadow != NULL)
		return dom_script_slot(node);
	return (struct dom_node *)(parent->host != NULL ? parent->host :
			parent);
}

/** Get the first node from a list of siblings that a slot shows. */
static struct dom_node *shown_in(dom_node_internal *n,
		const struct dom_node *slot)
{
	for (; n != NULL; n = n->next)
		if (dom_script_slot((struct dom_node *)n) == slot)
			return (struct dom_node *)n;
	return NULL;
}

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_shown_first(struct dom_node *node)
{
	struct dom_node *root, *found = NULL;

	if (shadows == 0)
		return (struct dom_node *)NODE(node)->first_child;
	if (NODE(node)->shadow != NULL)
		return (struct dom_node *)NODE(node)->shadow->first_child;
	if (is_slot(NODE(node))) {
		root = dom_script_root(node);
		if (NODE(root)->host != NULL)
			found = shown_in(NODE(root)->host->first_child, node);
		if (found != NULL)
			return found;
	}
	return (struct dom_node *)NODE(node)->first_child;
}

/* exported function documented in dom/core/script.h */
struct dom_node *dom_script_shown_next(struct dom_node *node)
{
	dom_node_internal *n = NODE(node);

	if (shadows == 0 || n->parent == NULL || n->parent->shadow == NULL)
		return (struct dom_node *)n->next;
	return shown_in(n->next, dom_script_slot(node));
}

/** Note the time of a change in all that is below a node. */
static void change_below(dom_node_internal *parent)
{
	dom_node_internal *n;

	parent->changed = now;
	for (n = parent->first_child; n != NULL; n = n->next)
		change_below(n);
}

/** Note the time of a change in a node and all nodes around it. */
static void change_around(dom_node_internal *n)
{
	struct dom_node *slot;

	for (; n != NULL && n->changed != now;
			n = NODE(dom_script_outer((struct dom_node *)n))) {
		n->changed = now;
		slot = dom_script_slot((struct dom_node *)n);
		if (slot != NULL)
			change_around(NODE(slot));
	}
}

static const struct dom_script_children *children_change;
static const struct dom_script_attribute_change *attribute_change;

/* exported function documented in dom/core/script.h */
const struct dom_script_attribute_change *dom_script_attribute_changed(void)
{
	return attribute_change;
}

/* exported function documented in dom/core/script.h */
void dom_script_set_attribute_change(
		const struct dom_script_attribute_change *change)
{
	attribute_change = change;
}

/* exported function documented in dom/core/script.h */
const struct dom_script_children *dom_script_children_change(void)
{
	return children_change;
}

/* exported function documented in dom/core/script.h */
void dom_script_set_children_change(const struct dom_script_children *change)
{
	children_change = change;
}

/* exported function documented in dom/core/script.h */
void dom_script_change(struct dom_node *node)
{
	dom_node_internal *n = NODE(node), *root;

	now++;
	if (shadows == 0) {
		for (; n != NULL; n = n->parent)
			n->changed = now;
		return;
	}
	if (n->shadow != NULL)
		change_below(n->shadow);
	if (is_slot(n)) {
		root = NODE(dom_script_root(node));
		if (root->host != NULL) {
			change_below(root);
			change_around(root->host);
		}
	}
	change_around(n);
}

/* exported function documented in dom/core/script.h */
uint32_t dom_script_changed(struct dom_node *node)
{
	return NODE(node)->changed;
}

/* exported function documented in dom/core/script.h */
void dom_script_set_plain(struct dom_node *node)
{
	NODE(node)->plain = now + 1;
}

/* exported function documented in dom/core/script.h */
bool dom_script_is_plain(struct dom_node *node)
{
	return NODE(node)->changed < NODE(node)->plain;
}

/* exported function documented in dom/core/script.h */
uint32_t dom_script_time(void)
{
	return now;
}

/* exported function documented in dom/core/script.h */
uint32_t dom_script_tree_time(void)
{
	return _dom_slot_time;
}

/** Set the owner of one node. */
static void set_owner(struct dom_document *doc, dom_node_internal *node)
{
	bool pending = node->pending_list.prev != &node->pending_list;

	if (pending)
		dom_node_remove_pending(node);
	node->owner = doc;
	if (pending)
		dom_node_mark_pending(node);
}

/* exported function documented in dom/core/script.h */
void dom_script_adopt(struct dom_document *doc, struct dom_node *node)
{
	dom_node_internal *child;

	if (NODE(node)->type == DOM_ELEMENT_NODE)
		_dom_element_set_owner((struct dom_element *)node, doc);
	set_owner(doc, NODE(node));
	if (NODE(node)->shadow != NULL)
		dom_script_adopt(doc, (struct dom_node *)NODE(node)->shadow);
	for (child = NODE(node)->first_child; child != NULL;
			child = child->next)
		dom_script_adopt(doc, (struct dom_node *)child);
}

/* exported function documented in dom/core/script.h */
void dom_script_mute(struct dom_document *doc, bool mute)
{
	doc->mute_mutation = mute;
}

/** Number of places for used names, a power of two */
#define USED 4096

static uint32_t used_names[2][USED / 32];

/** Get the place of a name, the same in upper and lower case. */
static uint32_t name_place(const char *name, size_t length)
{
	uint32_t hash = 0x811c9dc5;
	char c;

	while (length-- > 0) {
		c = *name++;
		if (c >= 'A' && c <= 'Z')
			c += 'a' - 'A';
		hash = (hash ^ (uint8_t) c) * 0x01000193;
	}
	return (hash ^ hash >> 15) % USED;
}

/* exported function documented in dom/core/script.h */
void dom_script_note_name(enum dom_script_names kind, struct dom_string *name)
{
	uint32_t place;

	if (name == NULL)
		return;
	place = name_place(dom_string_data(name),
			dom_string_byte_length(name));
	used_names[kind][place / 32] |= 1u << place % 32;
}

/* exported function documented in dom/core/script.h */
bool dom_script_name_used(enum dom_script_names kind, const char *name,
		size_t length)
{
	uint32_t place = name_place(name, length);

	return (used_names[kind][place / 32] & 1u << place % 32) != 0;
}

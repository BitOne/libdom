/*
 * This file is part of libdom.
 * Licensed under the MIT License,
 *                http://www.opensource.org/licenses/mit-license.php
 */

/**
 * \file
 * Quick access to the tree for a script engine.
 *
 * The functions that return nodes or strings do not add a reference.
 */

#ifndef dom_core_script_h_
#define dom_core_script_h_

#include <stdbool.h>

#include <dom/core/exceptions.h>
#include <dom/core/node.h>

struct dom_document;
struct dom_element;
struct dom_string;

/** Get the parent of a node. */
struct dom_node *dom_script_parent(struct dom_node *node);

/** Get the first child of a node. */
struct dom_node *dom_script_first(struct dom_node *node);

/** Get the last child of a node. */
struct dom_node *dom_script_last(struct dom_node *node);

/** Get the previous sibling of a node. */
struct dom_node *dom_script_previous(struct dom_node *node);

/** Get the next sibling of a node. */
struct dom_node *dom_script_next(struct dom_node *node);

/** Get the type of a node. */
dom_node_type dom_script_type(struct dom_node *node);

/** Get the document of a node, or the node itself for a document. */
struct dom_node *dom_script_owner(struct dom_node *node);

/** Get the name of a node without its prefix. */
struct dom_string *dom_script_name(struct dom_node *node);

/** Get the prefix of a node or NULL. */
struct dom_string *dom_script_prefix(struct dom_node *node);

/** Get the namespace of a node or NULL. */
struct dom_string *dom_script_namespace(struct dom_node *node);

/** Get the object that the script engine keeps for a node. */
void *dom_script_object(struct dom_node *node);

/** Set the object that the script engine keeps for a node. */
void dom_script_set_object(struct dom_node *node, void *object);

/** Get the box that the layout keeps for a node. */
void *dom_script_box(struct dom_node *node);

/** Set the box that the layout keeps for a node. */
void dom_script_set_box(struct dom_node *node, void *box);

/** Tell if any shadow root was made so far. */
bool dom_script_has_shadows(void);

/** Tell if a node is a slot of a shadow tree. */
bool dom_script_is_slot(struct dom_node *node);

/** Get the shadow root of an element, or NULL. */
struct dom_node *dom_script_shadow(struct dom_node *node);

/** Get the element of a shadow root, or NULL for other nodes. */
struct dom_node *dom_script_host(struct dom_node *node);

/** Make a fragment the shadow root of an element that has none. */
void dom_script_set_shadow(struct dom_node *element, struct dom_node *root);

/** How a shadow root works, bits */
enum dom_script_shadow_kind {
	DOM_SCRIPT_MANUAL_SLOTS = 1, /**< scripts give nodes their slot */
	DOM_SCRIPT_DELEGATES_FOCUS = 2 /**< the element has the focus of what
				is in the root */
};

/** Set how a shadow root works, bits of dom_script_shadow_kind. */
void dom_script_set_shadow_kind(struct dom_node *root, unsigned int kind);

/** Get how a shadow root works, bits of dom_script_shadow_kind. */
unsigned int dom_script_shadow_kind(struct dom_node *root);

/** Give a node its slot, or NULL, for a root with manual slots. */
void dom_script_assign_slot(struct dom_node *node, struct dom_node *slot);

/** Names that are noted when they are used first */
enum dom_script_names {
	DOM_SCRIPT_ELEMENTS, /**< names of elements */
	DOM_SCRIPT_NAMES /**< values of attributes with the name "name" */
};

/** Note that a name is used. */
void dom_script_note_name(enum dom_script_names kind, struct dom_string *name);

/**
 * Whether a name was ever used, in upper or lower case. The answer may be true
 * for a name that was not used, but it is never false for one that was.
 */
bool dom_script_name_used(enum dom_script_names kind, const char *name,
		size_t length);

/** Get the node at the top of the tree of a node. */
struct dom_node *dom_script_root(struct dom_node *node);

/** Get the slot that shows a child of an element with a shadow root. */
struct dom_node *dom_script_slot(struct dom_node *node);

/** Get the parent of a node in the tree that is shown, where shadow roots
 * take the place of the children of their element. */
struct dom_node *dom_script_shown_parent(struct dom_node *node);

/** Get the first child of a node in the tree that is shown. */
struct dom_node *dom_script_shown_first(struct dom_node *node);

/** Get the next sibling of a node in the tree that is shown. */
struct dom_node *dom_script_shown_next(struct dom_node *node);

/** Get the parent of a node, or the element of a shadow root. */
struct dom_node *dom_script_outer(struct dom_node *node);

/** Note a change of a node, which is also a change of all nodes around it. */
void dom_script_change(struct dom_node *node);

/** Get a number that changes when a node gets or loses children. */
uint32_t dom_script_tree_time(void);

/** What happened to the children of a node. */
struct dom_script_children {
	struct dom_node *first; /**< first new child, or NULL */
	struct dom_node *last; /**< last new child, or NULL */
	struct dom_node *previous; /**< child before the change, or NULL */
	struct dom_node *next; /**< child after the change, or NULL */
};

/**
 * Get what happened to the children of the target of a DOMSubtreeModified
 * event. Only valid while the event is handled.
 *
 * \return the change, or NULL if it was a change of the node itself
 */
const struct dom_script_children *dom_script_children_change(void);

/** Tell what the next DOMSubtreeModified event is about. NULL for the node. */
void dom_script_set_children_change(const struct dom_script_children *change);

/** What happened to an attribute */
struct dom_script_attribute_change {
	struct dom_node *node; /**< the element */
	struct dom_string *name; /**< name of the attribute */
	struct dom_string *old; /**< value before, or NULL */
};

/**
 * Get what happened to the attributes of the target of a DOMSubtreeModified
 * event. Only valid while the event is handled.
 *
 * \return the change, or NULL if it is not known
 */
const struct dom_script_attribute_change *dom_script_attribute_changed(void);

/** Tell what the next DOMSubtreeModified event is about, or NULL. */
void dom_script_set_attribute_change(
		const struct dom_script_attribute_change *change);

/** Get the time of the last change of a node or its content. */
uint32_t dom_script_changed(struct dom_node *node);

/** Note that a walk found nothing of interest in a node and below it. */
void dom_script_set_plain(struct dom_node *node);

/**
 * Tell if a node and all below it are as they were when
 * dom_script_set_plain() was called for the node.
 */
bool dom_script_is_plain(struct dom_node *node);

/** Get the time, which goes forward with each change of any node. */
uint32_t dom_script_time(void);

/** Move a node without a parent and all it holds to another document. */
void dom_script_adopt(struct dom_document *doc, struct dom_node *node);

/** Get the text of the first attribute with a name, any namespace. */
struct dom_string *dom_script_attribute(struct dom_element *element,
		const char *name, size_t length);

/** Get the text of the first attribute with an interned name. */
struct dom_string *dom_script_attribute_key(struct dom_element *element,
		const struct lwc_string_s *key);

/** Tell if an element has a class, given as an interned string. */
bool dom_script_has_class(struct dom_element *element,
		const struct lwc_string_s *key);

/** Tell if an element has no attribute with a name, whatever its case. */
bool dom_script_lacks_attribute(struct dom_element *element,
		const char *name, size_t length);

/** Get the number of form elements of all documents. */
unsigned int dom_script_forms(void);

/** Turn mutation events on or off for a document. */
void dom_script_mute(struct dom_document *doc, bool mute);

#endif

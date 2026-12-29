/*
 * This file is part of libdom.
 * Licensed under the MIT License,
 *			http://www.opensource.org/licenses/mit-license.php
 * Copyright 2009 Bo Yang <struggleyb.nku@gmail.com>
 */

#include <inttypes.h>
#include <stddef.h>

#include "utils/validate.h"

#include <dom/core/string.h>

#include "utils/character_valid.h"
#include "utils/namespace.h"
#include "utils/utils.h"

#include <parserutils/charset/utf8.h>

/* An combination of various tests */
/** Whether a byte may never be in a name. */
static bool ends_name(uint8_t c)
{
	return c == 0 || c == ' ' || c == '\t' || c == '\n' || c == '\f' ||
			c == '\r' || c == '/' || c == '>';
}

/**
 * Test whether the name is a valid name of an element.
 *
 * The rules are the ones of the DOM standard. A name that starts with a letter
 * may have almost all characters, as the HTML parser makes such names.
 *
 * \param name  The name need to be tested
 * \return true if ::name is valid, false otherwise.
 */
bool _dom_validate_name(dom_string *name)
{
	const uint8_t *s;
	size_t i, size;
	bool letter;

	if (name == NULL)
		return false;
	s = (const uint8_t *) dom_string_data(name);
	size = dom_string_byte_length(name);
	if (size == 0)
		return false;
	letter = (s[0] >= 'a' && s[0] <= 'z') || (s[0] >= 'A' && s[0] <= 'Z');
	if (letter == false && s[0] != ':' && s[0] != '_' && s[0] < 0x80)
		return false;
	for (i = 1; i < size; i++) {
		if (letter ? ends_name(s[i]) : s[i] < 0x80 &&
				!(s[i] >= 'a' && s[i] <= 'z') &&
				!(s[i] >= 'A' && s[i] <= 'Z') &&
				!(s[i] >= '0' && s[i] <= '9') &&
				s[i] != '-' && s[i] != '.' && s[i] != ':' &&
				s[i] != '_')
			return false;
	}
	return true;
}

/**
 * Test whether the name is a valid name of an attribute.
 *
 * \param name  The name need to be tested
 * \return true if ::name is valid, false otherwise.
 */
bool _dom_validate_attribute_name(dom_string *name)
{
	const uint8_t *s;
	size_t i, size;

	if (name == NULL)
		return false;
	s = (const uint8_t *) dom_string_data(name);
	size = dom_string_byte_length(name);
	for (i = 0; i < size; i++)
		if (ends_name(s[i]) || (s[i] == '=' && i > 0))
			return false;
	return size > 0;
}

/**
 * Test whether the name is a valid part of a name with a prefix.
 *
 * \param name  The name need to be tested
 * \return true if ::name is valid, false otherwise.
 */
bool _dom_validate_ncname(dom_string *name)
{
	return _dom_validate_attribute_name(name);
}


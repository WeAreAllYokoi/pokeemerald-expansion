#!/usr/bin/env python3
"""Fail if a pull request leaves a line of the form's "AI use" section empty.

Reads the pull request's description from the PR_BODY environment variable.
"""

import os
import re

FIELDS = ("Written by", "Reviewed by", "Art, music or sound made with")


def empty_fields(body: str) -> list[str]:
    """The fields that are missing from the description or have nothing after the colon."""
    text = re.sub(r"<!--.*?-->", "", body, flags=re.DOTALL)
    return [field for field in FIELDS if not re.search(rf"^- {field}:[ \t]*\S", text, re.MULTILINE)]


if __name__ == "__main__":
    empty = empty_fields(os.environ.get("PR_BODY", ""))
    if empty:
        raise SystemExit(
            f'Fill in the "AI use" section of the pull request\'s description: {"; ".join(empty)}. '
            'Give the model\'s name and version, or write "none".'
        )
    print("The AI section is filled in.")

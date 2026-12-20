#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Remove AI and agent attribution from a commit message.

Run as a commit-msg hook (see .pre-commit-config.yaml) or by hand with the
message file as the argument. Only attribution lines are removed: co-author and
similar trailers naming an AI assistant or coding agent, and "Generated with"
lines. Human co-authors and the rest of the message are kept.
"""

import re
import sys

AGENTS = (
    r"copilot|claude|anthropic|openai|chatgpt|codex|gemini|cursor(?:agent)?|devin|aider|"
    r"codeium|windsurf|tabnine|amazon q|codewhisperer|sweep|jules|zed agent"
)
TRAILER = re.compile(
    rf"^\s*(?:co-authored-by|generated-by|assisted-by|ai-assisted-by|made-with)\s*:.*\b(?:{AGENTS})\b.*$",
    re.IGNORECASE,
)
GENERATED = re.compile(rf"^\W*(?:generated|created|written)\s+(?:with|by|using)\b.*\b(?:{AGENTS})\b.*$", re.IGNORECASE)


def strip(message: str) -> str:
    kept = [line for line in message.splitlines() if not TRAILER.match(line) and not GENERATED.match(line)]
    # Drop the blank lines left at the end by removed trailers.
    while kept and not kept[-1].strip():
        kept.pop()
    return "\n".join(kept) + "\n" if kept else ""


def main(argv: list[str]) -> int:
    if len(argv) != 2:
        print(f"usage: {argv[0]} COMMIT_MESSAGE_FILE", file=sys.stderr)
        return 2
    with open(argv[1], encoding="utf-8") as f:
        message = f.read()
    cleaned = strip(message)
    if cleaned != message:
        with open(argv[1], "w", encoding="utf-8") as f:
            f.write(cleaned)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

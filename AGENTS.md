# AGENTS

LANG   this file uses the notation below. keep writing it in this notation.
FORM   RULE <topic> = <value>        hard rule
       RULE <topic> : <predicate>    hard rule, predicate form
       WHY  <reason>                 why the rule exists
       THEN <action>                 what to do when the rule triggers
       EX+  <good example>
       EX-  <bad example>
       REF  <path>                   where to look
       EXC  <exception>              where a rule is broken, and on whose word
READ   RULE is binding. WHY is context, not negotiable. EX is literal.

## Project

RULE product = ZMK firmware for the ClockworkPi uConsole keyboard
RULE lang = C, devicetree and Kconfig
RULE keymap.configuration = build-time devicetree
RULE firmware.offset = 0x08002000 for the stock USB DFU bootloader
RULE firmware.reference : the OLIMEXINO build measures memory use
THEN use a uConsole board target for hardware tests

## Files

RULE file.max_lines = 1000
THEN split by subject

## Comments

RULE comment.form : use C block comments above the item they describe
RULE comment.lang = simplified english

## Build

RULE build.env : run `make build` in the build service or a Zephyr environment
RULE build.cache : take cache settings from the caller
RULE checks : build the affected targets before reporting work done

## Commits

RULE commit : one subject per commit

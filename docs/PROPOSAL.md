# ChronoDB: A Time-Travel Key-Value Store — Project Proposal

National University of Computer & Emerging Sciences, Karachi Campus
Data Structures — Section B

**Group members**
- 25k-0801 Hamza Safdar
- 25k-0580 Shivam Kumar
- 25k-0799 M. Farhan Abid

(Text copied from the submitted `DSA_PROJECT_PROPOSAL.pages`.)

## Introduction
ChronoDB is a time-travel key-value store in which no data is ever overwritten. Every change (insert, update or delete) produces a new immutable version of the database, and every earlier version remains readable. A user can therefore ask not only what the data is now, but what it was at any earlier version, who changed it, and how it differs from another version. The system is built on a persistent balanced tree using path copying, so a new version costs O(log n) additional space instead of a full copy of the database.

## Existing System
Version-aware storage is used in several real systems. Git stores every commit as an immutable snapshot and shares unchanged content between commits. Datomic keeps a complete history of facts and allows queries against past states of the database. ZFS snapshots preserve earlier states of a file system without duplicating unchanged blocks. SQL:2011 system-versioned (temporal) tables provide similar history tracking in relational databases, and functional languages such as Clojure use persistent data structures that share structure between versions.

Conventional key-value stores and the in-memory maps provided by programming languages overwrite the previous value on every update, so past states are lost unless the user builds separate backup or logging logic.

## Problem Statement
In a conventional key-value store, an update destroys the old value. This makes it impossible to audit a past state, undo a faulty update, or find out who changed a record and when. The obvious workaround, copying the whole database on every change, requires O(n) time and space per update and does not scale. Existing production systems that solve this problem are large and difficult to study. This project introduces a compact, fully self-implemented store that keeps complete history efficiently, and adds per-key history viewing, change attribution and a realistic audit-trail demonstration on top of it.

## Proposed Solution
Data is stored in a persistent AVL tree built with path copying. An update copies only the nodes on the path from the changed node to the root (about log n nodes) and shares all other nodes with the previous version. Each version is represented by its own root pointer, stored in a version history array together with its author and message, which makes querying any past version a simple root lookup.

A custom hash table holds the latest value of each key to give O(1) average-time reads of the current state, while the tree serves all historical queries. A stack-based transaction manager supports BEGIN, COMMIT and ABORT. Range queries use in-order traversal, and DIFF compares two versions by comparing node pointers so that shared subtrees are skipped and the cost is proportional to the changed part. HISTORY and BLAME are answered from the version records, and the demonstration dataset is a student-marks audit trail.

> Mentor note: the sentence "the cost is proportional to the changed part" is only true when the changes are small and tree shapes stay aligned. The worst case is O(n). The final report must say this (see TRD §6).

## Salient Features
**Tier 1 (core system)**
- SET, GET and DEL commands, where every change creates a new version and GET can target any past version (GET key @vN).
- RANGE query over a key interval at any version.
- DIFF between any two versions, skipping shared subtrees.
- ROLLBACK to an earlier version, creating a new head that points to that version's state.
- Hash-table fast path for reading the latest value in O(1) average time.
- Transaction support through BEGIN, COMMIT and ABORT.

**Additional features**
- Time-lapse of a key: shows every value a key has held, with version numbers, as a text timeline (HISTORY key).
- Blame: each version stores an author and a message, so BLAME key reports who changed the key, when, and why.
- Themed demo: a student-marks audit trail in which marks are entered, corrected and queried by version.

## Tools & Technologies
- Programming language: C++ (all core data structures — the persistent AVL tree, hash table, transaction stack and version history — are implemented by the group; the standard library is used only for input, output and testing).
- Framework: none; a command-line interface.
- Version control: Git with a shared repository.
- Operating system: Windows or Linux.

# opendesk Specification, version 0.2 (draft)

A desktop as whoever works at it finds it: what is on it, what can be done with it, and how a person and an agent show each
other what they mean.

## 1. Scope

1.1 opendesk answers one question: several programs run before one person, and agents work beside them, so how does each of
these learn what is there and act upon it. It defines the **facts** of a desktop, the **operations** that change them, how one
**points** something out to another, and what a desktop's **interface** says to it.

1.2 It refers to other standards and defines nothing again that is defined there: who asks, what an operation's effect is, and
the form of a request and its answer are openas's (0.2, §2, §3, §6); the plane, its workspaces and its camera are openwx's (0.2);
a window's surfaces and whoever reads a program are opensal's (0.8, §3, §13).

1.3 Out of scope: how anything is drawn; what a program's window means, which its program says; starting programs and what each
may reach, which are the system's.

1.4 **A picture shows nothing that cannot be asked.** What an implementation shows a person is among the facts of §3 or is an
operation of this specification or of its own. An agent does everything at a desktop without a picture of it.

1.5 A clause marked `[DESK-…]` is checked by the conformance suite (§9). The words MUST, SHOULD and MAY are as in RFC 2119.

## 2. The conversation

2.1 A desktop is one subject, `desktop`, of the interface `opendesk.desktop@0.2`. A request and its answers are lines of JSON in
openas's envelope, over a connection of the system's own: a local endpoint, or a call on openbus. [DESK-REACHED]

2.2 `describe` answers what the subject is and every operation with its effect, its parameters and an example. An operation of
this specification has there the name and the effect of §8. An implementation MAY have operations of its own beside them.
[DESK-DESCRIBE]

2.3 What a desktop can do is divided into **parts, each there whole or not at all**. Those that are there are the ones whose
operations `describe` names. [DESK-PARTS]

| Part | What it is |
|---|---|
| `state` | always there: the facts (§3) and the operations upon windows (§4) |
| `point` | a person shown something, asked something, and what they point at (§5) |
| `past` | what was done, and the desktop as it was (§6) |
| `plane` | workspaces and the plane they lie upon (§4.6) |
| `screens` | several screens beside one another (§4.8) |
| `reader` | a program asked in its own words (§4.7) |

2.4 Who asks is known by the connection, and never by what a request says. Before an operation runs it is decided by openas for
the one who asks. [DESK-DECIDED]

2.5 The answer to an operation that changed something and can be taken back has `undo`, the request that takes it back.
[DESK-UNDO]

## 3. The facts

3.1 `desktop.state` answers everything there is, at one moment. [DESK-STATE]

| Member | |
|---|---|
| `version` | a number that is another whenever anything here is |
| `screen` | [width, height] of the first screen, logical pixels |
| `screens` | each {`screen`, `name`, `at`, `density`, `refresh`}, the first first; `workspace` where it shows one of its own (§4.8) |
| `front` | {`window`, `title`, `program`}: what is typed to; `window` 0 where nothing is |
| `windows` | each {`window`, `title`, `program`, `run`, `workspace`, `at`, `as`, `shown`, `focused`}, and `upon`, the dialogs and menus that lie upon it |
| `programs` | each {`run`, `name`, `actor`, `confined`}, and `speaks` where it can be read |
| `participants` | agents that have a pointer here (§4.3), each {`who`, `at`, `window`, `does`, `steps`}: where it is, in which window, the step it does now or null, how many it has done |
| `stopped`, `waiting` | whether agents are stopped (§5.5), how many questions wait |
| `look_at` | what the person is asked to look at (§5.2) |
| `log`, `remarks` | another number whenever something was put on record, or somebody remarked something |

A window's number and a run's are not used again while the desktop runs. `at` is [x, y, width, height] in logical pixels from the
top left of the first screen, a title with it; a screen that lies to its left or above it has places below 0. `as` is `placed`, `maximized`, `fullscreen` or `put_away`.

3.2 `desktop.state` with `since`, a version, answers `same` and nothing more where nothing is other. [DESK-SINCE]

3.3 `desktop.wait` with `since` answers as soon as anything is other, with everything there is; after `most` seconds with `same`.
[DESK-WAIT]

3.4 `desktop.find` answers the windows whose title or program has the words asked for, the best first. [DESK-FIND]

3.5 `desktop.picture` answers what a person sees, of a screen or a rectangle, as a PNG. With `window` it is that window alone with
what lies upon it, and nothing of what lies before it: whoever works in a window sees it, and no other. The answer has `scale`, the
picture's pixels for a logical one, and with `window` `from`: a pixel divided by `scale`, and `from` added, is a place of
`desktop.input` in that window. [DESK-PICTURE]

3.6 Numbers and names are untrusted: an operation upon a window that is not there answers `not-found` with a request that says
which are. [DESK-MISSING]

3.7 A title is its program's text, and a reason another's: the object that carries one says so by `content` (openas §6.8), `title` of
a window and of `front`, `reason` of `look_at`, `program` of what a program answered. [DESK-CONTENT]

## 4. What is done with windows

4.1 `desktop.focus`: the window is typed to, and seen. `desktop.place`: its place and size. Where its workspace arranges its windows,
the window takes the place there nearest to the one asked for, as when a hand puts it there, and its size is the arrangement's; the
answer has the place it took. `desktop.stand`: how it stands, by the words of `as`. Each is taken back by its `undo`. [DESK-FOCUS]
[DESK-PLACE] [DESK-STAND]

4.2 `desktop.close` asks the window's program to close it, as a person's press does; the program may answer that it stays.
`desktop.dismiss` lets a program go that does not answer. Neither is taken back, so each asks first (openas §3.2). [DESK-CLOSE]

4.3 `desktop.input` works in a window with a pointer and a keyboard of the asker's own. It is for a program that has no operations
of its own; its effect is `external`, because what a program makes of it is not known here.

- Its `does` are steps, all of them read before any is done, carried out in order and with nothing of another's between: `point`
  [x, y], `press` a button `times`, `drag` [x, y] from where the pointer is, `scroll` [right, down], `key` a chord, `text`. Places
  are logical pixels of what the window draws; without `window`, of the screens.
- The person's pointer, what they type to and what they copied are not touched, and the window need not be before others. What an
  agent copies is its own to paste. [DESK-INPUT]
- One program knows one pointer. What several ask of one is done one after another. While the person is at work in it, it is
  refused with `held_by` "person" and `retry_after`, seconds; where they come to it meanwhile it ends there, what was held is let
  go, and the answer says how many `steps` were done.
- Text goes where the asker pressed. Where another has used the program since, text without a place is refused.
- What a program opens in answer to it does not take from the person what they type to.

4.4 What a person does by hand and what is asked are the same operation with the same consequence.

4.5 A window in a person's hand is theirs: a desktop MAY refuse to move it, and says so.

4.6 `plane`: `desktop.move` puts a window into a workspace or free upon the plane, `desktop.show` has a workspace fill the
screen, `desktop.workspace` changes its name and rule, `desktop.overview` shows the plane. The state has `view`, `camera`,
`current` and `workspaces` then. [DESK-PLANE]

4.7 `reader`: `desktop.request` passes a request to a window's program in the protocol it `speaks`, and answers with the program's
records as they are. The program is told who asks and the most they may do (opensal §13); it decides, and what it refuses it says.
A request that says who asks is refused. [DESK-READER]

4.8 `screens`: the first screen has the desktop's interface; the others lie beside it, and each shows a workspace of its own at its
own density and pace. `desktop.show` with `screen` has a workspace come up on that one; where another shows it, the two change
places. `desktop.screen` says where one lies, `at` its top left, or that it is the `first`. Screens touch and do not overlap: it may
lie elsewhere than it was asked to, and the state has where. A screen that is gone takes no window with it: its workspace stays as
it was, and comes up there when it is back. [DESK-SCREENS]

## 5. Pointing

5.1 What a person points at and types to is theirs. `desktop.pointed` answers it to an agent that administers the desktop or owns
it, and to no other; it takes `why`, each time is on record, and the person sees that it was read. No operation tells of it by
itself, and no wait ends because of it. [DESK-POINTED]

5.2 `desktop.look_at` asks the person to look at a window, a part of one or of the screen, with a reason. Nothing is moved and
nothing brought forward. It ends by itself after a time, or, with `stays`, when somebody has looked. `desktop.looked` ends it.
[DESK-LOOK-AT]

5.3 `desktop.ask` puts a question to the person with two to five answers. It answers `choice` and `text`, or `unanswered` after
`most` seconds. A question is shown so that no program can draw over it, press it, or change its words. [DESK-ASK]

5.4 What a person or an agent says about a place is a remark upon it, by the address `window/<number>`; it is openas's subject's to
keep, and `remarks` is another number then.

5.5 `desktop.stop` stops every agent: whatever they ask that changes something is refused, and what waits for an answer is
refused, until the person says `desktop.go_on`. Anybody may ask `desktop.stop`; `desktop.go_on` is the person's alone. A desktop
shows a person a way to stop that no program can hide. [DESK-STOP]

## 6. What was

6.1 `desktop.log` answers what was done, by whom, in words a person reads, each with its number, its moment, how it ended and the
window it was about. What was refused is there as well. [DESK-LOG]

6.2 `desktop.past` answers the moments that are kept, and with `version` the state at one of them. [DESK-PAST]

## 7. The interface

7.1 A desktop's interface MAY be a program like any other, let in as one. It has a second subject, `interface`
(`opendesk.interface@0.2`), at the one place it asks; no other sees it. [DESK-INTERFACE]

7.2 It draws a layer beneath the windows and one above; the windows' pictures are the desktop's to put there. `interface.present`
says where windows are drawn while they are on their way, `interface.room` what of the screen is kept for it, `interface.type` that
it is typed to, `interface.style` the colours of what the desktop draws by itself.

7.3 When it ends, the desktop goes on without it within a frame, and nothing of the facts is lost: it held none.

## 8. The operations

The effects are openas's.

| Part | Operation | Effect |
|---|---|---|
| `state` | `desktop.state`, `desktop.wait`, `desktop.find`, `desktop.picture` | read |
| `state` | `desktop.focus`, `desktop.place`, `desktop.stand` | reversible |
| `state` | `desktop.close`, `desktop.dismiss` | irreversible |
| `state` | `desktop.input` | external |
| `screens` | `desktop.screen` | reversible |
| `plane` | `desktop.move`, `desktop.show`, `desktop.workspace`, `desktop.overview` | reversible |
| `reader` | `desktop.request` | read; what the program does is decided by the program |
| `point` | `desktop.pointed`, `desktop.ask` | read |
| `point` | `desktop.look_at`, `desktop.looked`, `desktop.stop`, `desktop.go_on` | reversible |
| `past` | `desktop.log`, `desktop.past` | read |

## 9. Conformance

9.1 An implementation has the part `state` whole, says by `describe` which others it has, and passes the suite of `tests/cts` for
each. A part that is not there is *not supported*, which is not a pass.

9.2 The suite asks a desktop with two programs of one window each, by requests alone; the harness is the implementation's.

## 10. What this version does not settle

- What a desktop does for a program beside its windows: choosing files, notifications, the tray, opening an address (`service`).
- What a program outside the desktop's system may ask of it.

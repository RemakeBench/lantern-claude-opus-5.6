"""Launch a command as a true daemon, detached from this process tree.

Copied from ~/kimodo-runpod/daemonize.py (unchanged logic), where it was the fix
for a watchdog that died with its parent and orphaned a billing pod:

macOS has NO `setsid` binary, so the `nohup setsid cmd &` recipe is a no-op
here, and subprocess(start_new_session=True) alone was NOT enough: the child
stayed a *descendant* of the shell, so a recursive process-tree kill (what
happens when a Claude session ends) still reached it.

Double-fork fixes both: after the first parent exits, the grandchild is
reparented to launchd (PPID 1) and is no longer in anyone's process tree, and
setsid() puts it in a fresh session with no controlling terminal so neither
SIGHUP nor a process-group kill can find it.

usage: daemonize.py <logfile> <cmd> [args...]
prints the daemon pid on stdout.
"""
import os, sys, signal

logfile, cmd = sys.argv[1], sys.argv[2:]

r, w = os.pipe()                       # child reports the final pid back to us
if os.fork() > 0:                      # ---- original process
    os.close(w)
    with os.fdopen(r) as f:
        pid = f.read().strip()
    os.wait()                          # reap the intermediate child immediately
    print(pid)
    sys.exit(0)

os.close(r)
os.setsid()                            # new session, no controlling terminal
if os.fork() > 0:                      # ---- intermediate child
    os._exit(0)                        # exits -> grandchild reparents to launchd

# ---- grandchild: the actual daemon
signal.signal(signal.SIGHUP, signal.SIG_IGN)   # survives exec as SIG_IGN
os.write(w, f'{os.getpid()}\n'.encode())
os.close(w)

logfile = os.path.abspath(logfile)
os.chdir('/')                          # inherit no doomed cwd; all paths absolute
fd = os.open(os.devnull, os.O_RDONLY); os.dup2(fd, 0); os.close(fd)
fd = os.open(logfile, os.O_WRONLY | os.O_CREAT | os.O_APPEND, 0o644)
os.dup2(fd, 1); os.dup2(fd, 2); os.close(fd)
os.execvp(cmd[0], cmd)

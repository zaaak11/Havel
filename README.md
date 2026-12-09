# Havel
A lightweight Linux container runtime written in C, built around namespaces, cgroups, filesystem isolation and networking

## 1. Utilisation

Toutes les commandes nécessitent les droits root sudo

havel run [--mem MB] [--pids N] [id] [image (only alpine for now)] [args...]
exemple : "sudo ./havel run --mem 50 --pids 20 container1 alpine bin/sleep 1000 &"

havel ps
havel stop [id]
havel rm [id]
havel inspect [id]

#les options :

--mem MB
--pids N
--detach

## 2. Prérequis

Linux avec **cgroup v2** ("stat -fc %T /sys/fs/cgroup" affiche "cgroup2fs"), OverlayFS et les namespaces activés. Testé sur Ubuntu sous WSL2 (noyau 6.18).
Accès root.
gcc et make.


## 3. Installer make et gcc


## 4. Installer l'image Alpine

sudo ./script-image.sh

# 3. Dans /Havel executer make, et puis executer les commandes


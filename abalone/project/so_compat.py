"""The Rainbow Shell: as chamadas de arquivo dos ajudantes do Abalone que mudam entre Linux e Windows.

No Linux (e no macOS) são exatamente as de antes: O_NOFOLLOW, O_NONBLOCK, O_CLOEXEC, fcntl.flock, dono = geteuid,
fsync da pasta. No Windows: abertura binária e não herdável, recusa de ponto de nova análise (link simbólico, junção)
antes de abrir, trava com msvcrt.locking (conflita com a do motor, LockFileEx), dono sempre aceito (a proteção é a
pasta do próprio usuário) e fsync de pasta dispensado (não existe lá; o NTFS registra a troca de nome no diário).
"""
import errno
import os
import stat

WINDOWS = os.name == 'nt'
NOFOLLOW = getattr(os, 'O_NOFOLLOW', 0)
NONBLOCK = getattr(os, 'O_NONBLOCK', 0)
CLOEXEC = getattr(os, 'O_CLOEXEC', 0) | getattr(os, 'O_NOINHERIT', 0)
BINARY = getattr(os, 'O_BINARY', 0)

if WINDOWS:
    import msvcrt
else:
    import fcntl


def sem_link(caminho, pode_faltar=False):
    """Windows: recusa (ELOOP) se o caminho é link ou junção. No Linux o O_NOFOLLOW da abertura já faz isso."""
    if not WINDOWS:
        return
    try:
        st = os.lstat(caminho)
    except FileNotFoundError:
        if pode_faltar:
            return
        raise
    if stat.S_ISLNK(st.st_mode) or getattr(st, 'st_file_attributes', 0) & 0x400:   # FILE_ATTRIBUTE_REPARSE_POINT
        raise OSError(errno.ELOOP, 'link recusado', str(caminho))


def abrir(caminho, flags, modo=0o600):
    """os.open com as proteções de cada sistema (flags = O_RDONLY/O_RDWR/O_CREAT... sem as de proteção)."""
    sem_link(caminho, pode_faltar=bool(flags & os.O_CREAT))
    return os.open(caminho, flags | NOFOLLOW | CLOEXEC | BINARY, modo)


def abrir_leitura(caminho):
    """Leitura sem seguir link e sem bloquear (FIFO), como antes no Linux."""
    sem_link(caminho)
    return os.open(caminho, os.O_RDONLY | NOFOLLOW | NONBLOCK | CLOEXEC | BINARY)


def dono(st):
    """O arquivo é do próprio usuário (Linux: st_uid == geteuid; Windows: sempre, pasta do usuário)."""
    return True if WINDOWS else st.st_uid == os.geteuid()


def travar(fd):
    """Trava exclusiva sem esperar; BlockingIOError se outra sessão (ou o motor) já travou."""
    if not WINDOWS:
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        return
    try:
        os.lseek(fd, 0, os.SEEK_SET)
        msvcrt.locking(fd, msvcrt.LK_NBLCK, 1)
    except OSError as e:
        raise BlockingIOError(errno.EAGAIN, 'travado por outra sessão') from e


def sincronizar_pasta(pasta):
    """fsync da pasta depois de trocar um nome (Linux). No Windows não existe: nada a fazer."""
    if WINDOWS:
        return
    dfd = os.open(pasta, os.O_RDONLY | os.O_DIRECTORY)
    try:
        os.fsync(dfd)
    finally:
        os.close(dfd)

"""Linux ctypes binding for the REDP research core; no persistent issuer."""
import ctypes as C
from pathlib import Path

class Engine:
    def __init__(self, library=None):
        self.lib = lib = C.CDLL(str(library or Path(__file__).resolve().parent / 'build/libredp.so'))
        U, P = C.c_uint32, C.c_void_p
        lib.redp_error.argtypes = []; lib.redp_error.restype = C.c_char_p
        lib.redp_initial.argtypes = [C.c_char_p, C.c_char_p, C.c_size_t, U]; lib.redp_initial.restype = P
        lib.redp_expand.argtypes = [P, U, U, C.c_int]; lib.redp_expand.restype = P
        for name in ('redp_at', 'redp_rank'):
            f = getattr(lib, name); f.argtypes = [P, U, C.POINTER(U)]; f.restype = C.c_int
        lib.redp_free.argtypes = [P]; lib.redp_free.restype = None
    def error(self):
        return RuntimeError(self.lib.redp_error().decode())
    def initial(self, key, context, size):
        if not isinstance(key, bytes) or len(key) != 32:
            raise ValueError('32-byte key required')
        if not isinstance(context, str) or not context:
            raise ValueError('nonempty context required')
        if not 32769 <= size <= 2**32-1:
            raise ValueError('unsupported size')
        v = context.encode('utf-8')
        return Plan(self, self.lib.redp_initial(key, v, len(v), size), size)

class Plan:
    def __init__(self, engine, handle, size):
        self.engine, self.handle, self.size = engine, handle, size
        if not handle: raise engine.error()
    def close(self):
        if self.handle:
            self.engine.lib.redp_free(self.handle); self.handle = None
    def __enter__(self): return self
    def __exit__(self, *args): self.close()
    def _open(self):
        if not self.handle: raise RuntimeError('closed plan')
    def expand(self, size, issued, cache=True):
        self._open()
        if not 32769 <= size <= 2**32-1-self.size or not 0 <= issued <= self.size:
            raise ValueError('unsupported growth')
        return Plan(self.engine, self.engine.lib.redp_expand(self.handle, size, issued, int(cache)), self.size+size)
    def _query(self, operation, x):
        self._open()
        if not 0 <= x < self.size: raise ValueError('out of range')
        out = C.c_uint32()
        if getattr(self.engine.lib, operation)(self.handle, x, C.byref(out)):
            raise self.engine.error()
        return out.value
    def at(self, i): return self._query('redp_at', i)
    def rank(self, x): return self._query('redp_rank', x)

class NamespacedPlan:
    """Internal ID view; caller allocates unique immutable slots and owns the Plan."""
    def __init__(self, plan, slot):
        if type(slot) is not int or not 0 <= slot < 2**32:
            raise ValueError('slot must be a uint32')
        self.plan, self.slot = plan, slot
    def at(self, rank):
        return (self.slot << 32) | self.plan.at(rank)
    def rank(self, identifier):
        if type(identifier) is not int or not 0 <= identifier < 2**64:
            raise ValueError('identifier must be a uint64')
        if identifier >> 32 != self.slot:
            raise ValueError('identifier belongs to another namespace')
        return self.plan.rank(identifier & (2**32 - 1))

error('un:deux', 'non')
try, error('a:b', 'attrapee'), catch, end
e = MException.last; fprintf('derniere : %s %s\n', e.identifier, e.message)
MException.last('reset')
e = MException.last; fprintf('oubliee : %d\n', numel(e.message))

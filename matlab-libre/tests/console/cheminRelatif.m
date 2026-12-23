% Lance par CTest sous un chemin relatif : la pile d'une erreur et DBSTACK
% donnent le chemin entier du fichier, celui de mfilename('fullpath'), meme
% apres un changement de dossier.
ici = [mfilename('fullpath') '.m'];
assert(isfile(ici))
cd(tempdir);
try
    error('essai:chemin', 'z');
catch e
    assert(strcmp(e.stack(1).file, ici), 'pile : %s', e.stack(1).file);
end
s = dbstack('-completenames');
assert(strcmp(s(1).file, ici), 'dbstack : %s', s(1).file);
assert(strcmp([mfilename('fullpath') '.m'], ici));
enFonction(ici);
disp('chemin entier');

function enFonction(ici)
    try
        error('essai:chemin', 'z');
    catch e
        assert(strcmp(e.stack(1).file, ici) && strcmp(e.stack(2).file, ici));
    end
end

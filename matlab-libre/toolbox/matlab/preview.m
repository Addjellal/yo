function t = preview(nomFichier, opts)
%PREVIEW Les huit premières lignes d'un fichier, lu avec des options.
%   T = PREVIEW(FICHIER,OPTS) rend une table des huit premières rangées que
%   READTABLE lirait avec les options OPTS de DETECTIMPORTOPTIONS, toutes
%   variables comprises.
%
%   Exemple :
%      f = [tempname '.csv'];
%      writematrix(rand(20, 2), f);
%      height(preview(f, detectImportOptions(f)))      % 8
%      delete(f);
%
%   Voir aussi DETECTIMPORTOPTIONS, READTABLE, HEAD.
    if ~isa(opts, 'matlab.io.ImportOptions')
        error('MATLAB:textio:io:NotImportOptions', ...
              'The second input must be an import options object.');
    end
    opts.SelectedVariableNames = 1:numel(opts.VariableNames);
    t = readtable(nomFichier, opts);
    t = t(1:min(8, height(t)), :);
end

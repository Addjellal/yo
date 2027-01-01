function v = getvaropts(opts, variables)
%GETVAROPTS Les réglages de variables dans des options d'import.
%   V = GETVAROPTS(OPTS) rend un objet VariableImportOptions par variable ;
%   V = GETVAROPTS(OPTS,VARIABLES) ceux des variables désignées par leurs
%   noms ou leurs rangs. Ses propriétés — Name, Type, FillValue,
%   TreatAsMissing... — se changent par SETVAROPTS.
%
%   Exemple :
%      f = [tempname '.csv'];
%      writelines(["x,y"; "1,a"], f);
%      v = getvaropts(detectImportOptions(f), 'y');
%      v.Type               % 'char'
%      delete(f);
%
%   Voir aussi SETVAROPTS, SETVARTYPE, DETECTIMPORTOPTIONS.
    if ~isa(opts, 'matlab.io.ImportOptions')
        error('MATLAB:textio:io:NotImportOptions', ...
              'The first input must be an import options object.');
    end
    if nargin < 2
        v = opts.VariableOptions;
    else
        v = [opts.Variables{opts.rangs(variables)}];
    end
end

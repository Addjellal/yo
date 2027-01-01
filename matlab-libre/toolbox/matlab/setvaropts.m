function opts = setvaropts(opts, varargin)
%SETVAROPTS Change les réglages de variables dans des options d'import.
%   OPTS = SETVAROPTS(OPTS,NOM,VALEUR,...) règle toutes les variables.
%   OPTS = SETVAROPTS(OPTS,VARIABLES,NOM,VALEUR,...) règle celles que
%   VARIABLES désigne, par leurs noms ou leurs rangs.
%
%   Les réglages sont les propriétés que rend GETVAROPTS : 'FillValue', ce
%   qui remplace une valeur manquante ou illisible ; 'TreatAsMissing', les
%   textes à tenir pour manquants ; 'InputFormat' et 'DatetimeFormat', les
%   formats de lecture et d'affichage d'une date ; 'Type' ; 'Name'.
%
%   Exemple :
%      f = [tempname '.csv'];
%      writelines(["x,y"; "1,2"; ",4"], f);
%      opts = setvaropts(detectImportOptions(f), 'x', 'FillValue', -1);
%      t = readtable(f, opts);
%      t.x'                 % [1 -1]
%      delete(f);
%
%   Voir aussi GETVAROPTS, SETVARTYPE, DETECTIMPORTOPTIONS, READTABLE.
    if ~isa(opts, 'matlab.io.ImportOptions')
        error('MATLAB:textio:io:NotImportOptions', ...
              'The first input must be an import options object.');
    end
    if mod(numel(varargin), 2) == 1
        rangs = opts.rangs(varargin{1});
        varargin(1) = [];
    else
        rangs = 1:numel(opts.Variables);
    end
    permis = {'Name', 'Type', 'FillValue', 'TreatAsMissing', 'InputFormat', 'DatetimeFormat'};
    for k = 1:2:numel(varargin)
        ou = find(strcmpi(permis, char(varargin{k})), 1);
        if isempty(ou)
            error('MATLAB:textio:io:UnknownParameter', ...
                  'Unknown variable option ''%s''.', char(varargin{k}));
        end
        valeur = varargin{k + 1};
        for j = rangs
            if strcmp(permis{ou}, 'Type')
                opts = poserType(opts, j, valeur);
                continue
            end
            v = opts.Variables{j};
            if strcmp(permis{ou}, 'TreatAsMissing'), valeur = cellstr(valeur); end
            v.(permis{ou}) = valeur;
            opts.Variables{j} = v;
        end
    end
end

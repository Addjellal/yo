classdef VariableImportOptions
%VARIABLEIMPORTOPTIONS Comment importer une variable d'un fichier.
%   GETVAROPTS rend un de ces objets pour chaque variable des options que
%   DETECTIMPORTOPTIONS a faites, et SETVAROPTS les change.
%
%   Propriétés :
%     Name             le nom de la variable
%     Type             'double', 'char', 'string', 'datetime', 'logical'...
%     FillValue        ce qui remplace une valeur manquante ou illisible ;
%                      vide, la valeur manquante du type
%     TreatAsMissing   les textes à tenir pour manquants
%     InputFormat      pour une date écrite en texte, son format
%     DatetimeFormat   le format d'affichage des dates
%
%   Exemple :
%      f = [tempname '.xlsx'];
%      writecell({'x'; 1; []}, f);
%      o = setvaropts(detectImportOptions(f), 'x', 'FillValue', 0);
%      v = getvaropts(o, 'x');
%      v.Type            % 'double'
%      delete(f);
%
%   Voir aussi GETVAROPTS, SETVAROPTS, SETVARTYPE, DETECTIMPORTOPTIONS.
    properties
        Name = ''
        Type = 'double'
        FillValue = []
        TreatAsMissing = {}
        InputFormat = ''
        DatetimeFormat = ''
    end
    methods
        function o = VariableImportOptions(nom, type)
            if nargin > 0
                o.Name = nom;
                o.Type = type;
            end
        end
    end
end

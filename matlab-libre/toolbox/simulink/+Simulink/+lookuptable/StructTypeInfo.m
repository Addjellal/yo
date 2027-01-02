classdef StructTypeInfo
%STRUCTTYPEINFO Le type de structure d'un objet de table dans le code généré.
%   S = SIMULINK.LOOKUPTABLE.STRUCTTYPEINFO ; S.Name nomme le type,
%   S.DataScope dit où il se définit ('Auto', 'Exported' ou 'Imported') et
%   S.HeaderFileName dans quel fichier d'en-tête. SIMULINK.LOOKUPTABLE et
%   SIMULINK.BREAKPOINT en portent un, StructTypeInfo. MatLibre le garde
%   et l'enregistre ; son code généré ne le lit pas.
%
%   Exemple :
%      s = Simulink.lookuptable.StructTypeInfo;
%      s.Name = 'TableMoteur';
%      s.DataScope                        % 'Auto'
%
%   Voir aussi SIMULINK.LOOKUPTABLE, SIMULINK.BREAKPOINT.
    properties
        Name = ''
        DataScope = 'Auto'
        HeaderFileName = ''
    end
    methods
        function s = set.Name(s, v)
            s.Name = matlibre_sl_parametre('texte', v, 'Name');
        end
        function s = set.DataScope(s, v)
            s.DataScope = matlibre_sl_parametre('choix', v, 'DataScope', ...
                                                {'Auto', 'Exported', 'Imported'});
        end
        function s = set.HeaderFileName(s, v)
            s.HeaderFileName = matlibre_sl_parametre('texte', v, 'HeaderFileName');
        end
    end
end

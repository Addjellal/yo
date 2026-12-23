classdef ResultDetails < handle
%RESULTDETAILS Ajoute aux Details des résultats de tests.
%   La propriété ResultDetails des données que reçoit un greffon :
%   APPEND(R, CHAMP, VALEUR) ajoute VALEUR au champ CHAMP de Details, dans
%   chaque résultat que l'étape concerne ; le champ se crée s'il n'existe
%   pas. Un résultat déjà définitif ne change plus.
%
%   Exemple :
%      d = matlab.unittest.plugins.plugindata.ResultDetails([], []);
%      isvalid(d)    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.TESTRUNNERPLUGIN, MATLAB.UNITTEST.TESTRESULT.
    properties (Access = private)
        Session
        Indices
    end
    methods
        function r = ResultDetails(session, indices)
            r.Session = session;
            r.Indices = indices;
        end
        function append(r, champ, valeur)
            champ = char(champ);
            if ~isvarname(champ)
                error('MatLibre:unittest:champ', '"%s" is not a valid field name.', champ);
            end
            ajouterDetail(r.Session, r.Indices, champ, valeur);
        end
    end
end

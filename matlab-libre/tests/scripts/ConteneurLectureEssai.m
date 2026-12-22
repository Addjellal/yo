classdef ConteneurLectureEssai
%CONTENEURLECTUREESSAI Proprietes en lecture seule qui contiennent des objets.
%   Pour les tests : on peut ecrire une propriete d'un objet poignee range
%   dans une propriete SetAccess = private, pas celle d'une valeur.
%
%   Exemple :
%      c = ConteneurLectureEssai();
%      c.Poignee.n = 7;
%      c.Poignee.n        % 7
    properties (SetAccess = private)
        Poignee
        Valeur
        Liste
        Carte
        Indexee
        Tableau
    end
    methods
        function obj = ConteneurLectureEssai()
            obj.Poignee = CompteurAReference();
            obj.Valeur = struct('n', 1);
            obj.Liste = {CompteurAReference()};
            obj.Carte = containers.Map();
            obj.Indexee = PoigneeSubsasgnEssai();
            obj.Tableau = [CompteurAReference() CompteurAReference()];
        end
    end
end

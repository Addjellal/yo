classdef Chart < matlibre_sf_vue
%STATEFLOW.CHART Un diagramme d'états : ce que contient un bloc Chart.
%   SFNEW ou ADD_BLOCK('sflib/Chart',...) posent un bloc Chart vide ;
%   FIND(SFROOT,'-isa','Stateflow.Chart','Path',CHEMIN) rend son objet.
%
%   Propriétés : Name, ActionLanguage ('MATLAB' ou 'C'), StateMachineType,
%   Decomposition ('EXCLUSIVE_OR' ou 'PARALLEL_AND'), ExecuteAtInitialization,
%   InitializeOutput, ChartUpdate ('INHERITED', 'DISCRETE' et sa SampleTime,
%   ou 'CONTINUOUS'), EnableNonTerminalStates, NonTerminalMaxCounts,
%   Description, Document, Tag ; en lecture, Path et Id. GET et SET en lisent
%   ou en posent plusieurs.
%
%   O = FIND(CH,CRITERES...) cherche dans le diagramme, lui compris :
%   'Propriete',VALEUR ; '-isa',CLASSE ; '-regexp' devant un motif ;
%   '-property',NOM ; '-method',NOM ; '-function',F ; '-depth',N ; '-not',
%   '-and', '-or' et '-xor' entre eux. GETCHILDREN(CH) rend ce qu'il contient
%   directement, DEFAULTTRANSITIONS(CH) ses transitions par défaut. Plusieurs
%   objets viennent en colonne, aucun en [].
%
%   Ne se simulent pas, et se refusent quand on simule : Mealy et Moore,
%   ChartUpdate à 'CONTINUOUS', les super-pas. Un diagramme en langage C
%   s'évalue comme du MATLAB.
%
%   Exemple :
%      sfnew diagrammeEssai
%      ch = find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'diagrammeEssai/Chart');
%      s = Stateflow.State(ch);
%      s.Name = 'A';
%      etats = find(ch, '-isa', 'Stateflow.State');
%      etats.Name                         % 'A'
%      close_system('diagrammeEssai', 0);
%
%   Voir aussi SFNEW, SFROOT, STATEFLOW.STATE, STATEFLOW.TRANSITION, STATEFLOW.DATA.
    methods
        function o = Chart(varargin)
            if nargin ~= 2
                error('Stateflow:API:InvalidParent', ...
                      'Create a chart with SFNEW or ADD_BLOCK(''sflib/Chart'',...).');
            end
            o@matlibre_sf_vue('Chart', varargin{:});
        end

        function trouves = find(o, varargin)
            trouves = matlibre_sf_api('trouver', o, varargin);
        end

        function enfants = getChildren(o)
            enfants = matlibre_sf_api('enfants', o.Bloc, o.Numero);
        end

        function t = defaultTransitions(o)
            t = matlibre_sf_api('transitions', o.Bloc, o.Numero, 'defaut');
        end

        % Un diagramme ne se supprime qu'avec son bloc : c'est un refus.
        function delete(o, varargin)
            matlibre_sf_api('supprimer', o.Bloc, 0);
        end
    end
end

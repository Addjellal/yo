classdef FixationEssai < matlab.unittest.fixtures.Fixture
% Une fixation à soi : elle note dans journalTests ce qu'on lui demande.
    properties (SetAccess = immutable)
        Nom
    end
    properties
        Refaire = false
    end
    methods
        function f = FixationEssai(nom)
            f.Nom = nom;
            f.SetupDescription = ['Pose ' nom];
            f.TeardownDescription = ['Ote ' nom];
        end
        function setup(f)
            global journalTests
            journalTests{end + 1} = ['setup ' f.Nom];
            addTeardown(f, @() f.noter('premier'));
            addTeardown(f, @() f.noter('second'));
        end
        function teardown(f)
            f.noter('teardown');
        end
        function noter(f, quoi)
            global journalTests
            journalTests{end + 1} = [quoi ' ' f.Nom];
        end
        function changer(f, valeur)
            f.Refaire = valeur;
        end
    end
    methods (Access = protected)
        function oui = isCompatible(f, autre)
            oui = strcmp(f.Nom, autre.Nom);
        end
        function oui = needsReset(f)
            oui = f.Refaire;
        end
    end
end

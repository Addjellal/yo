function id = getRunIDByIndex(rang)
%SIMULINK.SDI.GETRUNIDBYINDEX L'identifiant du passage d'un rang donné.
%   ID = SIMULINK.SDI.GETRUNIDBYINDEX(RANG) rend l'identifiant du passage
%   de rang RANG, de 1 à SIMULINK.SDI.GETRUNCOUNT, dans l'ordre de leur
%   création. Effacer un passage décale le rang des suivants ; leurs
%   identifiants ne changent pas.
%
%   Exemple :
%      id = Simulink.sdi.createRun('Essai');
%      dernier = Simulink.sdi.getRunIDByIndex(Simulink.sdi.getRunCount);
%      dernier == id                            % true
%      Simulink.sdi.deleteRun(id);
%
%   Voir aussi SIMULINK.SDI.GETRUN, SIMULINK.SDI.GETALLRUNIDS.
    passages = matlibre_sdi_depot('passages');
    if ~(isnumeric(rang) && isscalar(rang) && rang == round(rang) && rang >= 1 && ...
         rang <= numel(passages))
        error('MatLibre:sdi:RangPassage', ...
              'The run index must be an integer between 1 and %d, the number of runs.', ...
              numel(passages));
    end
    id = passages{rang}.ID;
end

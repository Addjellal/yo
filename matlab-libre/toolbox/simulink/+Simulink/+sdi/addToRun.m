function ids = addToRun(id, varargin)
%SIMULINK.SDI.ADDTORUN Ajoute des signaux à un passage de l'inspecteur.
%   IDS = SIMULINK.SDI.ADDTORUN(ID,"vars",V1,V2,...) importe les variables
%   V1, V2... dans le passage ID et rend les identifiants des signaux
%   ajoutés. IDS = SIMULINK.SDI.ADDTORUN(ID,"namevalue",SOURCES,VALEURS)
%   importe celles de la cellule VALEURS, et
%   IDS = SIMULINK.SDI.ADDTORUN(ID,"file",FICHIER) celles d'un fichier .mat.
%
%   Exemple :
%      id = Simulink.sdi.createRun('Essai');
%      Simulink.sdi.addToRun(id, 'vars', timeseries([1; 2], [0 1]));
%      Simulink.sdi.getRun(id).SignalCount      % 1
%      Simulink.sdi.deleteRun(id);
%
%   Voir aussi SIMULINK.SDI.CREATERUN, SIMULINK.SDI.RUN.
    noms = cell(1, numel(varargin));
    for k = 1:numel(varargin)
        noms{k} = inputname(k + 1);
    end
    ids = matlibre_sdi_importer(Simulink.sdi.getRun(id), '-noms', noms, varargin{:});
end

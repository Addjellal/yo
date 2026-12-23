function varargout = exportRun(ids, varargin)
%SIMULINK.SDI.EXPORTRUN Rend les signaux d'un passage, ou les écrit.
%   D = SIMULINK.SDI.EXPORTRUN(ID) range les signaux du passage ID dans un
%   Simulink.SimulationData.Dataset. Si ID est un vecteur, D a un élément
%   par passage, chacun un Dataset.
%   SIMULINK.SDI.EXPORTRUN(ID,To="file",Filename=F) les écrit dans un
%   fichier .mat, sous le nom data : le seul format que MatLibre écrive ici.
%
%   Exemple :
%      ts = timeseries([1; 2], [0 1], 'Name', 'a');
%      id = Simulink.sdi.createRun('Essai', 'vars', ts);
%      d = Simulink.sdi.exportRun(id);
%      d{1}.Values.Data(2)                      % 2
%      Simulink.sdi.deleteRun(id);
%
%   Voir aussi SIMULINK.SDI.RUN, SIMULINK.SDI.SIGNAL.
    passages = cell(1, numel(ids));
    for k = 1:numel(ids)
        passages{k} = Simulink.sdi.getRun(ids(k));
    end
    if numel(passages) == 1
        [varargout{1:nargout}] = matlibre_sdi_exporter(passages{1}.matlibre_signaux, false, ...
                                                       varargin{:});
    else
        [varargout{1:nargout}] = matlibre_sdi_exporter(passages, false, varargin{:});
    end
end

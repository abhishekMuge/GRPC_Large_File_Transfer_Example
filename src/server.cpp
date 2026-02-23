#include <iostream>
#include <fstream>
#include <grpcpp/grpcpp.h>
#include "file_transfer.grpc.pb.h"

using grpc::Server;
using grpc::ServerBuilder;
using grpc::ServerContext;
using grpc::Status;
using grpc::ServerReader;
using grpc::ServerWriter;

using FileTransfer::FileService;
using FileTransfer::FileChunk;
using FileTransfer::UploadStatus;
using FileTransfer::FileRequest;

//File and download logic
class FileServiceImpl final : public FileService::Service {
public:
    Status UploadFile(ServerContext *context, 
                    ServerReader<FileChunk>* reader,
                    UploadStatus *response) override 
    {
        FileChunk chunk;
        std::ofstream outfile;
        bool file_opened = false;

        while(reader->Read(&chunk)) {
            if(!file_opened) {
                std::string server_path = "server_storage/" + chunk.filename();
                outfile.open(server_path, std::ios::binary);
                if(!outfile.is_open()) {
                    response->set_success(false);
                    response->set_message("Failed to open file");
                    return Status::OK;
                }
                file_opened = true;
            }
            outfile.seekp(chunk.offset());
            outfile.write(chunk.data().data(), chunk.data().size());

            if((!outfile.good())) {
                response->set_success(false);
                response->set_message("file write error");
                return Status::OK;
            }
            if(chunk.eof()) {
                break;
            }
        }
        if(outfile.is_open()) outfile.close();
        response->set_success(true);
        response->set_message("Upload Successfull");
        return Status::OK;
    }

    Status DownloadFile(ServerContext *context, const FileRequest *request, ServerWriter<FileChunk> *writer) override {
        std::string server_path = "server_storage/" + request->filename();
        std::cout << "Download request for: "
          << server_path << std::endl;
        std::ifstream infile(server_path, std::ios::binary);
        if(!infile.is_open()) {
            return Status(grpc::NOT_FOUND, "File Not Found");
        }

        const size_t chunk_size = 1 << 20; //1MB
        char buffer[chunk_size];
        int64_t offset = 0;

        while(!infile.eof()) {
            infile.read(buffer, chunk_size);
            std::streamsize bytes_read = infile.gcount();
            if(bytes_read > 0 ) {
                FileChunk chunk;
                chunk.set_filename(request->filename());
                chunk.set_data(buffer, bytes_read);
                chunk.set_offset(offset);
                chunk.set_eof(false);

                if(!writer->Write(chunk)) {
                    std::cout << "Client disconnected or write failed\n";
                    break;
                }
                offset += bytes_read;
            }
        }
        FileChunk final_chunk;
        final_chunk.set_eof(true);
        writer->Write(final_chunk);
        return Status::OK;
    }
};


void RunServer() {
    std::string server_address("0.0.0.0:50051");
    FileServiceImpl service;

    ServerBuilder builder;
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
    builder.RegisterService(&service);

    std::unique_ptr<Server> server(builder.BuildAndStart());
    std::cout << "Server Listening On IP & Port" << server_address << std::endl;
    server->Wait();
}

int main() {
    RunServer();
    return 0;
}
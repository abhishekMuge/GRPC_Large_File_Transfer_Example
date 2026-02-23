#include <grpcpp/grpcpp.h>
#include "file_transfer.grpc.pb.h"
#include <fstream>
#include <iostream>

using grpc::Channel;
using grpc::ClientContext;
using grpc::Status;
using grpc::ClientWriter;
using grpc::ClientReader;

using FileTransfer::FileService;
using FileTransfer::FileChunk;
using FileTransfer::UploadStatus;
using FileTransfer::FileRequest;

class FileClient {
public:
    FileClient(std::shared_ptr<Channel> channel)
        : stub_(FileService::NewStub(channel)) {}

    void UploadFile(const std::string& filename) {

        ClientContext context;
        UploadStatus status_response;

        std::unique_ptr<ClientWriter<FileChunk>> writer(
            stub_->UploadFile(&context, &status_response));

        std::ifstream infile(filename, std::ios::binary);
        const size_t chunk_size = 1 << 20; // 1MB
        char buffer[chunk_size];
        int64_t offset = 0;

        while (!infile.eof()) {
            infile.read(buffer, chunk_size);
            std::streamsize bytes_read = infile.gcount();

            if (bytes_read > 0) {
                FileChunk chunk;
                chunk.set_filename(filename);
                chunk.set_data(buffer, bytes_read);
                chunk.set_offset(offset);
                chunk.set_eof(false);

                writer->Write(chunk);
                offset += bytes_read;
            }
        }

        FileChunk final_chunk;
        final_chunk.set_eof(true);
        writer->Write(final_chunk);

        writer->WritesDone();
        Status status = writer->Finish();

        if (status.ok())
            std::cout << status_response.message() << std::endl;
        else
            std::cout << "Upload failed\n";
    }

    void DownloadFile(const std::string& filename) {

        ClientContext context;
        FileRequest request;
        request.set_filename(filename);

        std::unique_ptr<ClientReader<FileChunk>> reader(
            stub_->DownloadFile(&context, request));

        std::ofstream outfile("downloaded_" + filename,
                              std::ios::binary);

        FileChunk chunk;
        while (reader->Read(&chunk)) {

            if (chunk.eof())
                break;

            outfile.seekp(chunk.offset());
            outfile.write(chunk.data().data(),
                          chunk.data().size());
        }

        Status status = reader->Finish();
        if (status.ok())
            std::cout << "Download successful\n";
        else {
            std::cout << "Error Occured:" << std::endl;
        }
    }

private:
    std::unique_ptr<FileService::Stub> stub_;
};

int main() {

    FileClient client(
        grpc::CreateChannel("localhost:50051",
        grpc::InsecureChannelCredentials()));

    client.UploadFile("largefile_5GB.bin");
    client.DownloadFile("largefile_5GB.bin");

    return 0;
}